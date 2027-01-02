// Remote ID Sender: ESP32-C3 + Betaflight MAVLink (nur Empfang), Bluetooth 4 Legacy
// Arduino IDE: Board "ESP32C3 Dev Module", "USB CDC On Boot: Enabled"
// Bibliothek: NimBLE-Arduino 2.x (h2zero)
// Selbstbau / nicht zertifiziert. Betreiber- und Gerätekennung bleiben absichtlich leer.

#include <NimBLEDevice.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include "ota_public_key.h"
#if defined(UPDATE_SIGN) && REMOTEID_OTA_PUBLIC_KEY_READY
#include "RemoteIDOta.h"
#endif

// ---- Einstellungen ----
const char OPERATOR_ID[] = "";          // Absichtlich leer; nur gueltigen Betreiber-ID-Wert eintragen
const char REMOTE_ID_ID[] = "";          // Absichtlich leer; keine ANSI/CTA-Seriennummer
const char CONFIG_AP_SSID[] = "Remote ID EU ESP32 FC";
const char WIFI_AP_PASSWORD[] = "Remote ID"; // Standardpasswort; kann in den Einstellungen geaendert werden
const int  RX_PIN = 20;                 // FC TX1 -> ESP32-C3 GPIO20 (RX)
const long BAUD = 57600;
const int STATUS_LED_PIN = 4;           // Optional: externe LED (GPIO4 -> Vorwiderstand ~470R -> LED -> GND).
                                         // Das SuperMini-Board hat keine eigene LED; ohne angeschlossene
                                         // LED bleibt der Pin einfach unbeschaltet und ungenutzt.
const uint32_t WDT_TIMEOUT_MS = 15000;  // Watchdog: Neustart, falls die Hauptschleife haengenbleibt.
const uint32_t HOME_WARN_MS = 60000;    // Nach dieser Zeit ohne Home-Punkt einmalig warnen.

// ---- GPS-Daten ----
struct Gps {
  int32_t lat, lon, altMm;
  int32_t altEllipsoidMm;
  uint16_t vel, cog;
  uint8_t fix, sats;
  uint32_t ms;
  uint64_t unixUsec;
  bool altEllipsoidValid;
  uint8_t payloadLen;
};
Gps gps = {};
bool haveHome = false;
int32_t homeLat, homeLon, homeAltMm;

// ---- HEARTBEAT (Armed-Status vom FC) ----
bool fcArmed = false;
uint32_t heartbeatMs = 0;

NimBLEAdvertising *adv = nullptr;
NimBLEAdvertisementData advData; // Einmalige Datenstruktur, kein lokales Vector-Objekt pro Nachricht
bool advertisingRunning = false;
int lastAdvertisedType = -1;

 // ---- WLAN-Konfiguration (nur waehrend des Konfigurationsfensters) ----
WebServer configServer(80);
DNSServer configDns; // Captive Portal: lenkt alle DNS-Anfragen auf 192.168.0.1
Preferences configPrefs;
#if defined(UPDATE_SIGN) && REMOTEID_OTA_PUBLIC_KEY_READY
RemoteIDOta otaUpdater(configServer, OTA_PUBLIC_KEY, OTA_PUBLIC_KEY_LEN);
bool otaReady = false;
#endif
char configuredOperatorId[21] = {0};
char configuredRemoteId[21] = {0};
char configuredApPassword[64] = {0};
bool configPortalActive = false;
bool configClientSeen = false;
bool systemMessageEnabled = true;
uint32_t configStartedAt = 0;

bool copyConfigArg(const String &value, char *target, size_t targetSize) {
  if (value.length() >= targetSize) return false;
  for (size_t i = 0; i < value.length(); ++i) {
    uint8_t c = (uint8_t)value[i];
    if (c < 0x20 || c > 0x7E) return false;
  }
  value.toCharArray(target, targetSize);
  return true;
}

String htmlEscape(const char *value) {
  String out;
  for (const char *p = value; *p; ++p) {
    if (*p == '&') out += F("&amp;");
    else if (*p == '<') out += F("&lt;");
    else if (*p == '>') out += F("&gt;");
    else if (*p == '"') out += F("&quot;");
    else if (*p == '\'') out += F("&#39;");
    else out += *p;
  }
  return out;
}

void handleConfigRoot() {
  String page = F("<!doctype html><html lang='de'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<meta charset='utf-8'><title>Remote ID</title>"
                  "<style>body{font:16px sans-serif;max-width:420px;margin:1em auto;padding:0 12px;background:#f4f6f8}"
                  "main{background:white;padding:16px;border-radius:8px}label{display:block;margin:12px 0 4px}"
                  "input[type=text],input[type=password]{box-sizing:border-box;width:100%;padding:9px;font-size:16px}"
                  ".opt{display:flex;align-items:center;gap:10px;margin:14px 0}button{padding:10px 16px;font-size:16px}</style>"
                  "<main><h2>Remote ID</h2><form method='post' action='/save'>"
                  "<label>Gerätekennung / Basic ID</label><input type='text' name='remote_id' maxlength='20' value='");
  page += htmlEscape(configuredRemoteId);
  page += F("'><label>Betreiberkennung / Operator ID</label><input type='text' name='operator_id' maxlength='20' value='");
  page += htmlEscape(configuredOperatorId);
  page += F("'><label>WLAN-Passwort (leer lassen = unveraendert)</label>"
            "<input type='password' name='ap_password' minlength='8' maxlength='63' autocomplete='new-password' value=''>"
            "<p><small>Mindestens 8, maximal 63 druckbare ASCII-Zeichen. Neues Passwort gilt beim naechsten Start des Hotspots.</small></p>"
            "<p>Optionale Zusatznachricht</p><label class='opt'><input type='checkbox' name='system_enabled' value='1'");
  if (systemMessageEnabled) page += F(" checked");
  page += F("> Systemnachricht senden</label><button type='submit'>Speichern</button></form>"
            "<p><small>GPS, Location und Kennungsnachrichten bleiben aktiv. Leere IDs werden nicht gesendet.</small></p>"
            "</main></html>");
#if defined(UPDATE_SIGN) && REMOTEID_OTA_PUBLIC_KEY_READY
  if (otaReady) page.replace("</main>", "<p><a href='/update'>Signiertes Firmware-Update</a></p></main>");
#endif
  configServer.send(200, "text/html; charset=utf-8", page);
}

void handleConfigSave() {
  char newRemoteId[21] = {0};
  char newOperatorId[21] = {0};
  if (!copyConfigArg(configServer.arg("remote_id"), newRemoteId, sizeof(newRemoteId)) ||
      !copyConfigArg(configServer.arg("operator_id"), newOperatorId, sizeof(newOperatorId))) {
    configServer.send(400, "text/plain; charset=utf-8",
                      "Ungueltige Eingabe: maximal 20 druckbare ASCII-Zeichen pro Kennung.");
    return;
  }
  String passwordArg = configServer.arg("ap_password");
  if (passwordArg.length() > 0) {
    if (passwordArg.length() < 8 || passwordArg.length() > 63) {
      configServer.send(400, "text/plain; charset=utf-8",
                        "WLAN-Passwort muss 8 bis 63 Zeichen lang sein.");
      return;
    }
    for (size_t i = 0; i < passwordArg.length(); ++i) {
      uint8_t ch = (uint8_t)passwordArg[i];
      if (ch < 0x20 || ch > 0x7E) {
        configServer.send(400, "text/plain; charset=utf-8",
                          "WLAN-Passwort darf nur druckbare ASCII-Zeichen enthalten.");
        return;
      }
    }
    passwordArg.toCharArray(configuredApPassword, sizeof(configuredApPassword));
    configPrefs.putString("ap_password", configuredApPassword);
  }
  memcpy(configuredRemoteId, newRemoteId, sizeof(configuredRemoteId));
  memcpy(configuredOperatorId, newOperatorId, sizeof(configuredOperatorId));
  systemMessageEnabled = configServer.hasArg("system_enabled");
  configPrefs.putString("remote_id", configuredRemoteId);
  configPrefs.putString("operator_id", configuredOperatorId);
  configPrefs.putBool("system_enabled", systemMessageEnabled);
  configServer.send(200, "text/html; charset=utf-8",
                    "<!doctype html><meta charset='utf-8'><meta name='viewport' content='width=device-width'>"
                    "<h2>Gespeichert</h2><p>Die Einstellungen wurden dauerhaft gespeichert. Ein neues WLAN-Passwort gilt beim naechsten Start des Hotspots.</p><a href='/'>Zurueck</a>");
}


// ---- WLAN Remote ID: ASTM F3411 Wi-Fi Beacon ----
// Sendet dieselben OpenDroneID-Nachrichten wie BLE in einem Beacon-Message-Pack.
// Kein WLAN-Hotspot, keine Verbindung und kein DHCP-Dienst im Sendebetrieb.
bool wifiRemoteIdActive = false;
uint8_t wifiBeaconCounter = 0;
uint32_t lastWifiBeaconMs = 0;
uint32_t lastWifiErrorLogMs = 0;
uint8_t wifiStaMac[6] = {0};

bool startWifiRemoteId() {
  if (wifiRemoteIdActive) return true;
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, false);
  WiFi.setSleep(false);
  esp_err_t err = esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE);
  if (err == ESP_OK) err = esp_wifi_get_mac(WIFI_IF_STA, wifiStaMac);
  if (err != ESP_OK) {
    Serial.printf("WLAN-Remote-ID konnte nicht initialisiert werden: %s\\n", esp_err_to_name(err));
    WiFi.mode(WIFI_OFF);
    return false;
  }
  wifiRemoteIdActive = true;
  lastWifiBeaconMs = 0;
  Serial.println("WLAN-Remote-ID aktiv (ASTM Wi-Fi Beacon, Kanal 6).");
  return true;
}

void stopWifiRemoteId() {
  if (!wifiRemoteIdActive) return;
  wifiRemoteIdActive = false;
  WiFi.mode(WIFI_OFF);
}

void serviceWifiRemoteId() {
  if (!wifiRemoteIdActive || (uint32_t)(millis() - lastWifiBeaconMs) < 100UL) return;
  lastWifiBeaconMs = millis();

  uint8_t messages[4][25] = {};
  uint8_t count = 0;
  if (configuredRemoteId[0] != 0) basicId(messages[count++]);
  if (locationUsable()) location(messages[count++]);
  if (haveHome && systemMessageEnabled) systemMsg(messages[count++]);
  if (configuredOperatorId[0] != 0) operatorId(messages[count++]);
  if (count == 0) return;

  // 802.11 Beacon: Header, feste Beacon-Felder, SSID, Supported Rates, ASTM Vendor IE.
  uint8_t frame[192] = {};
  size_t p = 0;
  frame[p++] = 0x80; frame[p++] = 0x00; // Management / Beacon
  frame[p++] = 0x00; frame[p++] = 0x00; // Duration
  memset(frame + p, 0xFF, 6); p += 6;   // Broadcast DA
  memcpy(frame + p, wifiStaMac, 6); p += 6; // SA
  memcpy(frame + p, wifiStaMac, 6); p += 6; // BSSID
  frame[p++] = 0x00; frame[p++] = 0x00; // Sequence (vom Treiber gesetzt)
  p += 8;                                // Timestamp
  frame[p++] = 100; frame[p++] = 0;      // Beacon interval: 100 TU
  frame[p++] = 0x01; frame[p++] = 0x00;  // Capability: ESS
  const char ssid[] = "RID-REMOTEID";
  frame[p++] = 0x00; frame[p++] = sizeof(ssid) - 1;
  memcpy(frame + p, ssid, sizeof(ssid) - 1); p += sizeof(ssid) - 1;
  frame[p++] = 0x01; frame[p++] = 0x01; frame[p++] = 0x8C; // Supported rate 6 Mbps

  // Vendor IE: DD | len | FA:0B:BC | 0D | counter | F2 | 19 | count | ODID messages.
  const uint8_t ieLen = (uint8_t)(8 + count * 25);
  frame[p++] = 0xDD;
  frame[p++] = ieLen;
  frame[p++] = 0xFA; frame[p++] = 0x0B; frame[p++] = 0xBC;
  frame[p++] = 0x0D;
  frame[p++] = wifiBeaconCounter++;
  frame[p++] = 0xF2; // Message Pack header, version 2
  frame[p++] = 0x19; // ODID message size: 25 bytes
  frame[p++] = count;
  for (uint8_t i = 0; i < count; ++i) {
    memcpy(frame + p, messages[i], 25);
    p += 25;
  }

  esp_err_t err = esp_wifi_80211_tx(WIFI_IF_STA, frame, p, true);
  if (err != ESP_OK && (uint32_t)(millis() - lastWifiErrorLogMs) >= 5000UL) {
    lastWifiErrorLogMs = millis();
    Serial.printf("WLAN-Remote-ID Beacon fehlgeschlagen: %s\\n", esp_err_to_name(err));
  }
}

void stopConfigPortal() {
  if (!configPortalActive) return;
  configDns.stop();
  configServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  configPortalActive = false;
  Serial.println("Konfigurations-WLAN beendet.");
  startWifiRemoteId();
}

void startConfigPortal() {
  configuredRemoteId[0] = '\0';
  snprintf(configuredOperatorId, sizeof(configuredOperatorId), "%s", OPERATOR_ID);
  configPrefs.begin("ridcfg", false);
  configPrefs.getString("remote_id", configuredRemoteId, sizeof(configuredRemoteId));
  configPrefs.getString("operator_id", configuredOperatorId, sizeof(configuredOperatorId));
  snprintf(configuredApPassword, sizeof(configuredApPassword), "%s", WIFI_AP_PASSWORD);
  configPrefs.getString("ap_password", configuredApPassword, sizeof(configuredApPassword));
  if (strlen(configuredApPassword) < 8 || strlen(configuredApPassword) > 63) {
    snprintf(configuredApPassword, sizeof(configuredApPassword), "%s", WIFI_AP_PASSWORD);
  }
  systemMessageEnabled = configPrefs.getBool("system_enabled", true);

  configStartedAt = millis();
  configClientSeen = false;
  WiFi.mode(WIFI_AP);
  const IPAddress apIP(192, 168, 0, 1);
  const IPAddress gateway(192, 168, 0, 1);
  const IPAddress subnet(255, 255, 255, 0);
  if (!WiFi.softAPConfig(apIP, gateway, subnet)) {
    Serial.println("IP-Konfiguration des Hotspots fehlgeschlagen.");
    WiFi.mode(WIFI_OFF);
    startWifiRemoteId();
    return;
  }
  if (!WiFi.softAP(CONFIG_AP_SSID, configuredApPassword)) {
    Serial.println("Konfigurations-WLAN konnte nicht gestartet werden.");
    WiFi.mode(WIFI_OFF);
    startWifiRemoteId();
    return;
  }
  configServer.on("/", HTTP_GET, handleConfigRoot);
  configServer.on("/save", HTTP_POST, handleConfigSave);
  configServer.onNotFound(handleConfigRoot); // Captive-Portal-Erkennung von Handy/PC auf die Startseite leiten
#if defined(UPDATE_SIGN) && REMOTEID_OTA_PUBLIC_KEY_READY
  otaReady = otaUpdater.begin();
  if (!otaReady) Serial.println("OTA-Signaturpruefung konnte nicht initialisiert werden.");
#endif
  configServer.begin();
  configDns.start(53, "*", apIP); // Alle DNS-Anfragen auf den Hotspot umleiten (Captive Portal)
  configPortalActive = true;
  Serial.printf("Konfigurations-WLAN: %s | http://192.168.0.1 | Passwort: im Sketch festgelegt\n",
                CONFIG_AP_SSID);
}

void serviceConfigPortal() {
  if (!configPortalActive) return;
  configDns.processNextRequest();
  configServer.handleClient();
  uint8_t clients = WiFi.softAPgetStationNum();
  if (clients > 0) {
    configClientSeen = true;
  } else if (configClientSeen) {
    stopConfigPortal(); // Letztes WLAN-Geraet getrennt: sofort abschalten, ohne Nachfrist.
  } else if ((uint32_t)(millis() - configStartedAt) >= 180000UL) {
    stopConfigPortal(); // Nach drei Minuten ohne Verbindung abschalten.
  }
}


// ---- MAVLink (v1 und v2), nur GPS_RAW_INT ----
uint16_t crcAdd(uint16_t crc, uint8_t b) {
  uint8_t t = b ^ (uint8_t)crc;
  t ^= t << 4;
  return (crc >> 8) ^ ((uint16_t)t << 8) ^ ((uint16_t)t << 3) ^ (t >> 4);
}

void parseByte(uint8_t c) {
  static uint8_t f[300];
  static int n = 0, total = 0;

  if (n == 0 && c != 0xFD && c != 0xFE) return;
  if (n >= (int)sizeof(f)) { n = 0; total = 0; return; }
  f[n++] = c;

  bool v2 = f[0] == 0xFD;
  int hdr = v2 ? 10 : 6;

  if (n == 3) {
    total = hdr + f[1] + 2 + ((v2 && (f[2] & 1)) ? 13 : 0);
    if (total > (int)sizeof(f)) { n = 0; total = 0; return; }
  }
  if (n < 3 || n < total) return;
  n = 0;

  uint32_t id = v2
    ? ((uint32_t)f[7] | ((uint32_t)f[8] << 8) | ((uint32_t)f[9] << 16))
    : f[5];

  int len = f[1];
  uint8_t crcExtra;
  int minLen;
  if (id == 24) { crcExtra = 24; minLen = 30; }       // GPS_RAW_INT
  else if (id == 0) { crcExtra = 50; minLen = 9; }    // HEARTBEAT
  else return;
  if (len < minLen) return;

  uint16_t crc = 0xFFFF;
  for (int i = 1; i < hdr + len; i++) crc = crcAdd(crc, f[i]);
  crc = crcAdd(crc, crcExtra);
  if (crc != (uint16_t)(f[hdr + len] | (f[hdr + len + 1] << 8))) return;

  // Read directly from the static frame buffer; avoids a stack copy.
  const uint8_t *p = f + hdr;

  if (id == 0) {
    // MAVLink common.xml HEARTBEAT payload layout (byte offsets):
    // custom_mode 0, type 4, autopilot 5, base_mode 6, system_status 7, mavlink_version 8.
    // base_mode bit 7 (0x80) = MAV_MODE_FLAG_SAFETY_ARMED.
    fcArmed = (p[6] & 0x80) != 0;
    heartbeatMs = millis();
    return;
  }

  // MAVLink common.xml GPS_RAW_INT payload layout (byte offsets):
  // time_usec 0, lat 8, lon 12, alt 16, eph 20, epv 22,
  // vel 24, cog 26, fix_type 28, satellites_visible 29.
  memcpy(&gps.unixUsec, p, 8); // time_usec; only plausible Unix values are used
  memcpy(&gps.lat, p + 8, 4);
  memcpy(&gps.lon, p + 12, 4);
  memcpy(&gps.altMm, p + 16, 4); // MSL altitude
  memcpy(&gps.vel, p + 24, 2);
  memcpy(&gps.cog, p + 26, 2);
  gps.fix = p[28]; // fix_type
  gps.sats = p[29]; // satellites_visible
  gps.payloadLen = (uint8_t)len;
  gps.altEllipsoidValid = false;
  if (len >= 34) {
    memcpy(&gps.altEllipsoidMm, p + 30, 4); // MAVLink 2 extension: WGS84 ellipsoid altitude
    // Reject MAVLink's INT32_MAX unknown sentinel and physically implausible values.
    gps.altEllipsoidValid = gps.altEllipsoidMm != 2147483647L &&
                            gps.altEllipsoidMm >= -1000000L &&
                            gps.altEllipsoidMm <= 100000000L;
  }
  gps.ms = millis();
}

// ---- Open Drone ID ----
void put16(uint8_t *p, uint16_t v) { memcpy(p, &v, 2); }
void put32(uint8_t *p, uint32_t v)  { memcpy(p, &v, 4); }

bool utcUnixSeconds(uint64_t &seconds) {
  // MAVLink erlaubt Unix-Epoch ODER Zeit seit Boot. Nur frische, plausible Unix-Werte verwenden.
  if (millis() - gps.ms >= 3000 || gps.unixUsec < 1577836800000000ULL ||
      gps.unixUsec >= 4102444800000000ULL) return false; // nur plausible Unix-UTC-Werte 2020 bis 2099
  seconds = gps.unixUsec / 1000000ULL;
  return true;
}

bool gpsCoordinatesValid() {
  return gps.lat >= -900000000L && gps.lat <= 900000000L &&
         gps.lon >= -1800000000L && gps.lon <= 1800000000L;
}

bool locationUsable() {
  return haveHome && gps.fix >= 3 && gps.sats != 255 && gps.sats >= 4 &&
         gpsCoordinatesValid() && millis() - gps.ms < 3000 && gps.altEllipsoidValid;
}

void stopStaleLocationAdvertisement() {
  if (advertisingRunning && lastAdvertisedType == 1 && !locationUsable()) {
    adv->stop();
    advertisingRunning = adv->isAdvertising();
    if (!advertisingRunning) lastAdvertisedType = -1;
  }
}

// Optionale Status-LED an STATUS_LED_PIN (siehe Hinweis oben). Ohne angeschlossene
// LED hat dieser Pin keine sichtbare Wirkung und stoert nichts.
// Muster: Konfig-WLAN aktiv = sehr schnelles Blinken, sendet gueltige Position = Dauerlicht,
// Home gesetzt aber Fix gerade verloren = mittleres Blinken, GPS-Fix ohne Home = langsameres
// Blinken, noch kein Fix = sehr langsames Blinken.
void updateStatusLed() {
  static uint32_t lastToggle = 0;
  static bool ledOn = false;
  uint32_t now = millis();
  uint32_t period;
  bool solidOn = false;

  if (configPortalActive) period = 120;
  else if (locationUsable()) solidOn = true;
  else if (haveHome) period = 300;
  else if (gps.fix >= 3 && millis() - gps.ms < 3000) period = 600;
  else period = 1500;

  if (solidOn) {
    if (!ledOn) { ledOn = true; digitalWrite(STATUS_LED_PIN, HIGH); }
    return;
  }
  if (now - lastToggle >= period) {
    lastToggle = now;
    ledOn = !ledOn;
    digitalWrite(STATUS_LED_PIN, ledOn ? HIGH : LOW);
  }
}

uint16_t encAlt(float m) {
  return (uint16_t)constrain((int)lroundf((m + 1000.0f) * 2.0f), 0, 65535);
}

// Leitet den OpenDroneID-Status (0=undeclared,1=ground,2=airborne) aus dem
// MAVLink-HEARTBEAT des FC ab, statt ihn pauschal auf "undeclared" zu setzen.
// Ohne frisches Heartbeat bleibt der Status unbekannt.
uint8_t flightStatus() {
  if (millis() - heartbeatMs >= 3000) return 0; // kein aktuelles Heartbeat
  if (!fcArmed) return 1;                        // disarmed: am Boden
  bool fresh = gps.fix >= 3 && millis() - gps.ms < 3000;
  float height = (fresh && haveHome && gps.altEllipsoidValid)
                   ? (gps.altEllipsoidMm - homeAltMm) / 1000.0f : 0.0f;
  float speed = (fresh && gps.vel != 0xFFFF) ? gps.vel / 100.0f : 0.0f;
  return (height > 3.0f || speed > 3.0f) ? 2 : 1; // armed + bewegt sich: airborne, sonst noch am Boden
}

void basicId(uint8_t *m) {
  m[0] = 0x02; // Basic ID, Protokollversion 2
  m[1] = 0x12; // ID-Typ "Seriennummer", UA-Typ Multirotor
  strncpy((char *)(m + 2), configuredRemoteId, 20);
}

void location(uint8_t *m) {
  bool ok = gps.fix >= 3 && millis() - gps.ms < 3000;
  // OpenDroneID unknown horizontal speed = 255 m/s; unknown direction = 361 degrees.
  float speed = gps.vel != 0xFFFF ? gps.vel / 100.0f : 255.0f;
  int dir = gps.cog != 0xFFFF ? ((gps.cog + 50U) / 100U) % 360U : 361;
  float geoAltitude = gps.altEllipsoidValid ? gps.altEllipsoidMm / 1000.0f : -1000.0f;
  float height = (ok && haveHome && gps.altEllipsoidValid)
                   ? (gps.altEllipsoidMm - homeAltMm) / 1000.0f : -1000.0f;
  uint8_t status = flightStatus(); // aus MAVLink-HEARTBEAT (Armed-Status) abgeleitet

  bool west = dir >= 180;
  bool mult = speed > 63.75f;
  m[0] = 0x12;
  m[1] = (status << 4) | (west ? 2 : 0) | (mult ? 1 : 0);
  m[2] = west ? dir - 180 : dir;
  m[3] = mult ? (uint8_t)constrain((int)lroundf((speed - 63.75f) / 0.75f), 0, 255)
              : (uint8_t)constrain((int)lroundf(speed / 0.25f), 0, 255);
  m[4] = 63; // INV_SPEED_V: unbekannte Vertikalgeschwindigkeit
  put32(m + 5, ok ? gps.lat : 0);
  put32(m + 9, ok ? gps.lon : 0);
  put16(m + 13, 0); // Druckhoehe unbekannt
  put16(m + 15, encAlt(ok ? geoAltitude : -1000.0f));
  put16(m + 17, encAlt(height));
  uint64_t utc = 0;
  uint16_t stamp = 0xFFFF;
  if (ok && utcUnixSeconds(utc)) stamp = (uint16_t)((gps.unixUsec % 3600000000ULL) / 100000ULL);
  put16(m + 21, stamp); // Zehntelsekunden seit Beginn der UTC-Stunde
}

void systemMsg(uint8_t *m) {
  m[0] = 0x42;
  m[1] = 0x00; // Startpunkt; Klassifizierung nicht deklariert
  put32(m + 2, haveHome ? homeLat : 0);
  put32(m + 6, haveHome ? homeLon : 0);
  put16(m + 10, 1);
  m[17] = 0x00; // Kategorie/Klasse nicht deklariert
  put16(m + 18, encAlt(haveHome ? homeAltMm / 1000.0f : -1000.0f));
  uint64_t utc = 0;
  put32(m + 20, utcUnixSeconds(utc) && utc >= 1546300800ULL ? (uint32_t)(utc - 1546300800ULL) : 0xFFFFFFFFUL); // Sekunden seit 2019-01-01 UTC
}

void operatorId(uint8_t *m) {
  m[0] = 0x52; // Operator ID, Protokollversion 2
  memcpy(m + 2, configuredOperatorId, strnlen(configuredOperatorId, 20));
}

void sendMessage(int type) {
  static uint8_t counter[6] = {0};
  uint8_t b[31] = {0x1E, 0x16, 0xFA, 0xFF, 0x0D};
  uint8_t *m = b + 6;

  // Leere Kennungen nicht als gueltige Basic-ID/Operator-ID aussenden.
  if (type == 0 && configuredRemoteId[0] == 0) return;
  if (type == 1 && !locationUsable()) {
    if (advertisingRunning && lastAdvertisedType == 1) {
      adv->stop();
      advertisingRunning = adv->isAdvertising();
      if (!advertisingRunning) lastAdvertisedType = -1;
    }
    return;
  }
  if (type == 4 && (!haveHome || !systemMessageEnabled)) return;
  if (type == 5 && configuredOperatorId[0] == 0) return;

  if (type == 0) basicId(m);
  else if (type == 1) location(m);
  else if (type == 4) systemMsg(m);
  else operatorId(m);

  b[5] = counter[type]++;
  advData.clearData();
  if (!advData.addData(b, sizeof(b)) || !adv->setAdvertisementData(advData)) {
    // Bei einem BLE-Host-/Controllerfehler Advertising beenden und spaeter neu versuchen.
    adv->stop();
    advertisingRunning = adv->isAdvertising();
    if (!advertisingRunning) lastAdvertisedType = -1;
    return;
  }
  if (!adv->isAdvertising() && !adv->start()) {
    advertisingRunning = adv->isAdvertising();
    if (advertisingRunning) lastAdvertisedType = type;
    else lastAdvertisedType = -1;
    return;
  }
  advertisingRunning = adv->isAdvertising();
  if (advertisingRunning) lastAdvertisedType = type;
}

void setup() {
  Serial.begin(115200);
  Serial1.setRxBufferSize(1024);
  Serial1.begin(BAUD, SERIAL_8N1, RX_PIN, -1); // nur RX, kein ESP32-TX

  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);

  // Watchdog: ueberwacht nur die Hauptschleife (idle_core_mask=0), nicht den
  // Idle-Task, damit WLAN/BLE-Hintergrundarbeit keinen falschen Alarm ausloest.
  esp_task_wdt_config_t wdtConfig = { .timeout_ms = WDT_TIMEOUT_MS, .idle_core_mask = 0, .trigger_panic = true };
  esp_task_wdt_reconfigure(&wdtConfig);
  esp_task_wdt_add(NULL);

  NimBLEDevice::init("");
  bool powerSet = NimBLEDevice::setPower(9);
  Serial.printf("BLE TX power: requested=9 dBm set=%s actual=%d dBm\n",
                powerSet ? "OK" : "FEHLER", NimBLEDevice::getPower(NimBLETxPowerType::Advertise));
  adv = NimBLEDevice::getAdvertising();
  adv->setConnectableMode(BLE_GAP_CONN_MODE_NON);
  adv->setMinInterval(160); // 100 ms
  adv->setMaxInterval(160);

  startConfigPortal();

  // Advertising startet erst, wenn eine gueltige Nachricht vorliegt.
}

void loop() {
  esp_task_wdt_reset();
  serviceConfigPortal();
  serviceWifiRemoteId();
  while (Serial1.available()) parseByte(Serial1.read());
  stopStaleLocationAdvertisement();
  updateStatusLed();

  if (!haveHome && gps.fix >= 3 && gps.sats != 255 && gps.sats >= 8 &&
      gpsCoordinatesValid() && gps.altEllipsoidValid &&
      millis() - gps.ms < 3000) {
    homeLat = gps.lat;
    homeLon = gps.lon;
    homeAltMm = gps.altEllipsoidMm;
    haveHome = true;
  }

  static bool homeWarned = false;
  if (!haveHome && !homeWarned && millis() >= HOME_WARN_MS) {
    homeWarned = true;
    Serial.println("WARNUNG: Nach 60 s noch kein Home-Punkt gesetzt. "
                    "GPS-Antenne/Sichtfeld und MAVLink-Verkabelung pruefen.");
  }

  static uint32_t last = 0, lastLog = 0;
  static int i = 0;
  static const uint8_t order[] = {1, 0, 1, 4, 1, 5};

  if (millis() - last >= 150) {
    last = millis();
    int type = order[i++ % 6];
    sendMessage(type);
  }

  if (millis() - lastLog >= 1000) {
    lastLog = millis();
    Serial.printf("fix=%u sats=%u home=%d lat=%ld lon=%ld mavlen=%u ellipsoid=%u alt_msl_mm=%ld alt_ellipsoid_mm=%ld armed=%d hb_age_ms=%ld ID=%s\n",
                  gps.fix, gps.sats, haveHome, (long)gps.lat, (long)gps.lon,
                  gps.payloadLen, gps.altEllipsoidValid ? 1 : 0,
                  (long)gps.altMm, (long)(gps.altEllipsoidValid ? gps.altEllipsoidMm : 0),
                  fcArmed ? 1 : 0, (long)(millis() - heartbeatMs),
                  configuredRemoteId);
  }
}
