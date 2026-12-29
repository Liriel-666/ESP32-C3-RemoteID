// Remote ID Sender: ESP32-C3 + u-blox M10 GPS (direkt, ohne Flight Controller)
// Arduino IDE:
//   Board: ESP32C3 Dev Module
//   USB CDC On Boot: Enabled
// Bibliotheken:
//   NimBLE-Arduino 2.x (h2zero)
//   TinyGPSPlus (Mikal Hart)
//
// Anschluss:
//   M10 TX  -> ESP32-C3 GPIO20 (RX)
//   ESP32-C3 GPIO21 (TX) -> M10 RX (optional; derzeit keine Konfigurationsbefehle)
//   M10 GND -> ESP32-C3 GND
//
// Selbstbau / nicht zertifiziert. Betreiber- und Gerätekennung bleiben absichtlich leer.

#include <NimBLEDevice.h>
#include <TinyGPSPlus.h>
#include <stdlib.h>
#include <math.h>

// ---- Einstellungen ----
const char OPERATOR_ID[] = "";             // Absichtlich leer; nur gueltigen Betreiber-ID-Wert eintragen
const char REMOTE_ID_ID[] = "";             // Absichtlich leer; keine ANSI/CTA-Seriennummer
const int GPS_RX_PIN = 20;
const int GPS_TX_PIN = 21;                 // GPIO21 (TX) -> M10 RX, derzeit ungenutzt
const long GPS_BAUD = 9600;                // M10 UART-Standard; ggf. an GPS-Konfiguration anpassen

// ---- GPS / Home ----
TinyGPSPlus gps;
// GGA field 11 is geoid separation: HAE = MSL altitude + geoid separation.
// Register common u-blox NMEA talker IDs; only a fresh, valid value is accepted.
TinyGPSCustom geoidGP(gps, "GPGGA", 11);
TinyGPSCustom geoidGN(gps, "GNGGA", 11);
TinyGPSCustom geoidGA(gps, "GAGGA", 11);
TinyGPSCustom geoidGB(gps, "GBGGA", 11);
TinyGPSCustom geoidGL(gps, "GLGGA", 11);
// GGA-Fixqualitaet (Feld 6): Koordinaten allein bedeuten noch keinen gueltigen Fix.
TinyGPSCustom fixQualityGP(gps, "GPGGA", 6);
TinyGPSCustom fixQualityGN(gps, "GNGGA", 6);
TinyGPSCustom fixQualityGA(gps, "GAGGA", 6);
TinyGPSCustom fixQualityGB(gps, "GBGGA", 6);
TinyGPSCustom fixQualityGL(gps, "GLGGA", 6);
bool haveHome = false;
double homeLat = 0.0, homeLon = 0.0;
double homeAltM = 0.0; // WGS84 ellipsoid height

NimBLEAdvertising *adv = nullptr;
NimBLEAdvertisementData advData; // Wiederverwendet: kein lokales Vector-Objekt pro Nachricht

// ---- OpenDroneID Hilfsfunktionen ----
void put16(uint8_t *p, uint16_t v) { memcpy(p, &v, 2); }
void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

// Gregorianisches Datum -> Unix-Tage, ohne timegm()/dynamische Speicherverwaltung.
int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

bool utcUnixSeconds(uint64_t &seconds) {
  if (!gps.date.isValid() || !gps.time.isValid() ||
      gps.date.age() > 3000 || gps.time.age() > 3000) return false;
  const int y = gps.date.year();
  if (y < 2020 || y > 2099) return false;
  seconds = (uint64_t)(daysFromCivil(y, gps.date.month(), gps.date.day()) * 86400LL +
             gps.time.hour() * 3600UL + gps.time.minute() * 60UL + gps.time.second());
  return true;
}

uint16_t encAlt(double meters) {
  return (uint16_t)constrain((long)lround((meters + 1000.0) * 2.0), 0L, 65535L);
}

bool parseFreshNumber(TinyGPSCustom &field, double &value) {
  if (!field.isValid() || field.age() >= 3000) return false;
  const char *raw = field.value();
  if (raw == nullptr || raw[0] == '\\0') return false;
  char *end = nullptr;
  double parsed = strtod(raw, &end);
  if (end == raw || *end != '\\0' || !isfinite(parsed)) return false;
  value = parsed;
  return true;
}

bool getGeoidSeparation(double &meters) {
  return parseFreshNumber(geoidGN, meters) ||
         parseFreshNumber(geoidGP, meters) ||
         parseFreshNumber(geoidGA, meters) ||
         parseFreshNumber(geoidGB, meters) ||
         parseFreshNumber(geoidGL, meters);
}

bool validGgaQuality(TinyGPSCustom &field) {
  if (!field.isValid() || field.age() >= 3000) return false;
  const char *raw = field.value();
  return raw != nullptr && raw[0] != '\\0' && atoi(raw) > 0;
}

bool hasValidGgaFix() {
  return validGgaQuality(fixQualityGN) ||
         validGgaQuality(fixQualityGP) ||
         validGgaQuality(fixQualityGA) ||
         validGgaQuality(fixQualityGB) ||
         validGgaQuality(fixQualityGL);
}

bool gpsUsable() {
  double geoidSeparation = 0.0;
  return hasValidGgaFix() &&
         gps.location.isValid() &&
         gps.location.age() < 3000 &&
         gps.altitude.isValid() &&
         gps.altitude.age() < 3000 &&
         getGeoidSeparation(geoidSeparation) &&
         gps.satellites.isValid() &&
         gps.satellites.value() >= 4;
}

bool locationUsable() {
  // Position und Hoehenbezug sind entscheidend. Kurs/Geschwindigkeit duerfen
  // bei Stillstand fehlen und werden dann als OpenDroneID-unbekannt codiert.
  return gpsUsable();
}

double currentEllipsoidAltitudeM() {
  double geoidSeparation = 0.0;
  if (!gps.altitude.isValid() || !getGeoidSeparation(geoidSeparation)) return -1000.0;
  return gps.altitude.meters() + geoidSeparation;
}

double currentSpeedMps() {
  if (!gps.speed.isValid() || gps.speed.age() > 3000) return 255.0;
  return gps.speed.mps();
}

int currentCourseDeg() {
  if (!gps.course.isValid() || gps.course.age() > 3000) return 0; // Kurs nicht verfuegbar; Genauigkeit bleibt unbekannt
  int d = (int)round(gps.course.deg());
  return (d % 360 + 360) % 360;
}

void basicId(uint8_t *m) {
  m[0] = 0x02; // Basic ID, Protokollversion 2
  m[1] = 0x12; // ID-Typ Seriennummer, UA-Typ Multirotor
  strncpy((char *)(m + 2), REMOTE_ID_ID, 20);
}

void location(uint8_t *m) {
  bool ok = locationUsable();
  bool speedValid = gps.speed.isValid() && gps.speed.age() < 3000;
  bool directionValid = gps.course.isValid() && gps.course.age() < 3000;
  double speed = ok && speedValid ? currentSpeedMps() : 255.0;
  int dir = directionValid ? currentCourseDeg() : 0;
  double geoAltitude = ok ? currentEllipsoidAltitudeM() : -1000.0;
  double height = (ok && haveHome) ? geoAltitude - homeAltM : -1000.0;

  // Ein GPS-Empfaenger allein kann Boden-/Flugstatus nicht zuverlaessig erkennen.
  // Daher Status "undeclared" statt einer Schaetzung aus Hoehe oder Geschwindigkeit.
  uint8_t status = 0;

  // OpenDroneID: unbekannter Kurs wird als 361 Grad codiert (181 + EW-Bit).
  bool west = directionValid ? dir >= 180 : true;
  bool mult = speed > 63.75;

  m[0] = 0x12;
  m[1] = (status << 4) | (west ? 2 : 0) | (mult ? 1 : 0);
  m[2] = directionValid ? (west ? dir - 180 : dir) : 181;
  m[3] = mult ? (uint8_t)constrain((long)lround((speed - 63.75) / 0.75), 0L, 255L)
              : (uint8_t)constrain((long)lround(speed / 0.25), 0L, 255L);
  m[4] = 126; // Vertikalgeschwindigkeit unbekannt

  int32_t lat = ok ? (int32_t)llround(gps.location.lat() * 1e7) : 0;
  int32_t lon = ok ? (int32_t)llround(gps.location.lng() * 1e7) : 0;
  put32(m + 5, lat);
  put32(m + 9, lon);

  put16(m + 13, 0); // barometrische Höhe nicht verfügbar
  put16(m + 15, encAlt(geoAltitude));
  put16(m + 17, encAlt(height));
  uint64_t utc = 0;
  uint16_t stamp = 0xFFFF;
  if (ok && utcUnixSeconds(utc)) stamp = (uint16_t)((utc % 3600ULL) * 10ULL + gps.time.centisecond() / 10U);
  put16(m + 21, stamp); // Zehntelsekunden seit Beginn der UTC-Stunde
}

void systemMsg(uint8_t *m) {
  m[0] = 0x42;
  m[1] = 0x00; // Startpunkt; Klassifizierung nicht deklariert

  int32_t lat = haveHome ? (int32_t)llround(homeLat * 1e7) : 0;
  int32_t lon = haveHome ? (int32_t)llround(homeLon * 1e7) : 0;
  put32(m + 2, lat);
  put32(m + 6, lon);
  put16(m + 10, 1);

  m[17] = 0x00; // Kategorie/Klasse nicht deklariert
  put16(m + 18, encAlt(haveHome ? homeAltM : -1000.0));
  uint64_t utc = 0;
  put32(m + 20, utcUnixSeconds(utc) && utc >= 1546300800ULL ? (uint32_t)(utc - 1546300800ULL) : 0xFFFFFFFFUL); // Sekunden seit 2019-01-01 UTC
}

void operatorId(uint8_t *m) {
  m[0] = 0x52; // Operator ID, Protokollversion 2
  strncpy((char *)(m + 2), OPERATOR_ID, 20);
}

bool publishAdvertisement(const uint8_t *bytes, size_t length) {
  advData.clearData();
  if (!advData.addData(bytes, length)) return false;

  // Datenaktualisierung im laufenden Advertising versuchen. Falls der Stack
  // sie ablehnt, Advertising kurz stoppen, Daten setzen und wieder starten.
  bool wasAdvertising = adv->isAdvertising();
  bool updated = adv->setAdvertisementData(advData);
  if (!updated && wasAdvertising) {
    if (!adv->stop()) return false;
    updated = adv->setAdvertisementData(advData);
  }

  if (updated && !adv->isAdvertising()) return adv->start();
  if (!updated && wasAdvertising && !adv->isAdvertising()) adv->start();
  return updated;
}

void sendMessage(int type) {
  static uint8_t counter[6] = {0};

  // BLE Service Data (UUID 0xFFFA), OpenDroneID
  uint8_t b[31] = {0x1E, 0x16, 0xFA, 0xFF, 0x0D};
  uint8_t *m = b + 6;

  // Leere Kennungen nicht als gueltige Basic-ID/Operator-ID aussenden.
  if (type == 0 && REMOTE_ID_ID[0] == 0) return;
  if (type == 1 && (!haveHome || !locationUsable())) return;
  if (type == 4 && !haveHome) return;
  if (type == 5 && OPERATOR_ID[0] == 0) return;

  if (type == 0) basicId(m);
  else if (type == 1) location(m);
  else if (type == 4) systemMsg(m);
  else operatorId(m);

  b[5] = counter[type]++;

  if (!publishAdvertisement(b, sizeof(b))) {
    static uint32_t lastAdvError = 0;
    if (millis() - lastAdvError >= 1000) {
      lastAdvError = millis();
      Serial.println("BLE-Warnung: Advertising-Daten konnten nicht aktualisiert werden");
    }
  }
}

void setup() {
  Serial.begin(115200);

  // RX und TX initialisieren; TX wird derzeit nicht fuer GPS-Konfiguration verwendet.
  Serial1.setRxBufferSize(1024);
  Serial1.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  NimBLEDevice::init("");
  NimBLEDevice::setPower(9);

  adv = NimBLEDevice::getAdvertising();
  adv->setConnectableMode(BLE_GAP_CONN_MODE_NON);
  adv->setMinInterval(160); // 100 ms
  adv->setMaxInterval(160);

  sendMessage(0);
  adv->start();

  Serial.println("Remote ID standalone gestartet; warte auf M10-NMEA...");
}

void loop() {
  while (Serial1.available()) {
    char c = (char)Serial1.read();
    gps.encode(c);
  }

  // Home einmalig beim ersten brauchbaren GPS-Fix setzen.
  if (!haveHome && gpsUsable() && gps.satellites.value() >= 8) {
    haveHome = true;
    homeLat = gps.location.lat();
    homeLon = gps.location.lng();
    homeAltM = currentEllipsoidAltitudeM();
    if (homeAltM <= -1000.0) { haveHome = false; return; }

    Serial.printf("Home gesetzt: %.7f, %.7f, Hoehe %.1f m\n",
                  homeLat, homeLon, homeAltM);
  }

  static uint32_t lastTx = 0;
  static uint32_t lastLog = 0;
  static uint8_t i = 0;

  const uint8_t order[] = {1, 0, 1, 4, 1, 5};

  if (millis() - lastTx >= 150) {
    lastTx = millis();
    uint8_t type = order[i++ % 6];
    sendMessage(type);
  }

  if (millis() - lastLog >= 1000) {
    lastLog = millis();
    bool ok = gpsUsable();
    Serial.printf("GPS=%s sats=%u home=%u lat=%.7f lon=%.7f alt=%.1f m speed=%.1f m/s\n",
                  ok ? "OK" : "WAIT",
                  gps.satellites.isValid() ? gps.satellites.value() : 0,
                  haveHome ? 1 : 0,
                  gps.location.isValid() ? gps.location.lat() : 0.0,
                  gps.location.isValid() ? gps.location.lng() : 0.0,
                  gps.altitude.isValid() ? gps.altitude.meters() : 0.0,
                  gps.speed.isValid() ? gps.speed.mps() : 0.0);
  }
}
