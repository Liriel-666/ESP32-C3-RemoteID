# Arduino IDE: Installation, Kompilieren und Übertragen

Diese Anleitung beschreibt den normalen Weg mit der **Arduino IDE**. ESP-IDF, CMake oder ein eigener ESP32-Core sind dafür nicht erforderlich.

> **Status:** Experimenteller Prototyp, nicht zertifiziert. Die Firmware ist kein Nachweis einer EU-Konformität oder Zulassung.

## 1. Benötigte Software

1. **Arduino IDE 2.x** installieren: https://www.arduino.cc/en/software
2. In der Arduino IDE **Datei → Voreinstellungen** öffnen.
3. Unter „Zusätzliche Boardverwalter-URLs“ diese Adresse eintragen:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
4. **Werkzeuge → Board → Boardverwalter** öffnen.
5. Nach **esp32** suchen und **esp32 by Espressif Systems** installieren.
6. **Sketch → Bibliothek einbinden → Bibliotheken verwalten** öffnen und installieren:
   - **NimBLE-Arduino** von h2zero (2.x)
   - zusätzlich nur für die M10-Variante: **TinyGPSPlus** von Mikal Hart

Die FC/MAVLink-Variante benötigt TinyGPSPlus nicht.

## 2. ESP32-C3 in der Arduino IDE einstellen

ESP32-C3 per USB anschließen und einstellen:

- **Board:** ESP32C3 Dev Module
- **USB CDC On Boot:** Enabled
- **Partition Scheme:** Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)
- **Port:** den COM-Port (Windows) bzw. `/dev/...` (Linux/macOS) des ESP32-C3 auswählen

Wenn dein Board einen separaten USB-UART-Adapter verwendet, kann der Port anders heißen. Bei Problemen den richtigen Port im Geräte-Manager bzw. in der Systemübersicht prüfen.

### Warum diese Partitionierung?

Das Standardprofil weist der App nur etwa 1,25 MiB zu. Mit 4 MB Flash ist das unnötig knapp. **Minimal SPIFFS** reserviert zwei App-Slots mit jeweils 1.966.080 Byte (OTA-fähig) und nur einen kleinen SPIFFS-Bereich. Die Konfigurationsdaten werden weiterhin in NVS gespeichert; SPIFFS wird vom Sketch nicht verwendet. Die Firmware-Datei selbst wird dadurch nicht kleiner, aber sie hat mehr Platz zum Wachsen. Für beide Varianten muss dieses Schema in der Arduino IDE ausgewählt werden; der GitHub-Build verwendet dieselbe Einstellung.

## 3. Sketch für Arduino IDE vorbereiten

Die Arduino IDE erwartet, dass der Sketch-Ordner genauso heißt wie die Haupt- `.ino`-Datei. Lege daher für die jeweilige Variante einen eigenen Ordner an und kopiere die passende Datei hinein.

**FC/MAVLink:**

```
remoteid_fc_mavlink/
└── remoteid_fc_mavlink.ino
```

Quelle im Repository: `firmware/fc-mavlink/remoteid_fc_mavlink.ino`

**M10 Standalone:**

```
remoteid_m10_standalone/
└── remoteid_m10_standalone.ino
```

Quelle im Repository: `firmware/m10-standalone/remoteid_m10_standalone.ino`

Die beiden Varianten sind getrennte Programme. Nicht beide Sketches in denselben Ordner legen.

## 4. Kompilieren und auf den ESP32-C3 übertragen

1. Den gewünschten Sketch-Ordner öffnen.
2. Unter **Werkzeuge → Board** nochmals **ESP32C3 Dev Module** auswählen.
3. Unter **Werkzeuge → Port** den ESP32-C3 auswählen.
4. Auf **Überprüfen** (Häkchen) klicken. Damit wird der Sketch zunächst nur kompiliert.
5. Wenn keine Fehler erscheinen, auf **Hochladen** (Pfeil) klicken.
6. Warten, bis die IDE „Done uploading“ meldet.
7. Falls der Upload nicht startet: BOOT-Taste gedrückt halten, kurz RESET drücken, BOOT loslassen und erneut hochladen. Das ist bei manchen ESP32-C3-Boards nötig.

Der Upload überschreibt die bisherige Firmware auf dem ESP32-C3. Für die andere Hardwarevariante den anderen Sketch kompilieren und hochladen.

## 5. Verkabelung

### FC/MAVLink-Version

| Flight Controller | ESP32-C3 |
|---|---|
| TX1 | GPIO20 (RX) |
| GND | GND |

- UART-Geschwindigkeit: **57600 Baud**.
- Der Flight Controller muss MAVLink 2 mit `GPS_RAW_INT` auf diesem UART ausgeben.
- ESP32-C3 TX wird nicht angeschlossen.
- Ohne gültige/frische GPS-Daten und gültigen ellipsoidischen Höhenwert wird keine Location-Nachricht ausgesendet.

### M10-Standalone-Version

| u-blox M10 | ESP32-C3 |
|---|---|
| TX | GPIO20 (RX) |
| RX | GPIO21 (TX), optional |
| GND | GND |

- UART-Geschwindigkeit im Sketch: **9600 Baud**. Prüfe, ob dein M10-Modul tatsächlich so eingestellt ist.
- GPIO21 ist vorbereitet, sendet aktuell aber keine Konfigurationsbefehle.
- Keine Versorgungsspannung anhand der Modulbezeichnung erraten; Versorgung und Logikpegel des konkreten GPS-Boards prüfen.

## 6. WLAN-Konfiguration

Beim Start öffnet der ESP32-C3 einen passwortgeschützten Konfigurations-Hotspot. Die SSIDs sind `Remote ID EU ESP32 FC` (FC-Version) und `Remote ID EU ESP32 M10` (M10-Version). Mit dem Smartphone verbinden und im Browser **http://192.168.0.1** öffnen.

- Das Standardpasswort lautet **Remote ID** (9 Zeichen).
- Das Passwort kann im Webmenü unter **WLAN-Passwort** geändert werden. Ein leeres Feld lässt das bisherige Passwort unverändert.
- Ein neu gespeichertes Passwort wird im ESP32-NVS gespeichert und beim nächsten Hotspot-Start aktiv.
- FC- und M10-Gerät speichern ihre Passwörter unabhängig voneinander.
- Ohne verbundenes WLAN-Gerät schaltet sich der Hotspot nach drei Minuten ab.
- Sobald mindestens ein Gerät verbunden ist, bleibt der Hotspot aktiv. Wird das letzte Gerät getrennt, wird der Hotspot sofort abgeschaltet.

Der ESP32-C3 teilt sich die Funkhardware für WLAN und BLE. Während der Konfiguration laufen WLAN-AP und BLE zeitgleich; BLE-Verhalten und Empfang können dadurch beeinflusst werden. Nach Abschalten des Hotspots bleibt WLAN aus.

## 7. Wichtige Hinweise zum Betrieb

- Beide Sketches verwenden **BLE Legacy Advertising auf 1M PHY**. Das ist der Arduino-kompatible Übertragungsweg mit der breitesten Smartphone-Unterstützung.
- Diese Arduino-Version aktiviert **kein BLE Extended Advertising / Coded PHY**.
- Die Betreiber-ID und die interne Gerätekennung bleiben absichtlich leer. Deshalb werden Basic ID und Operator ID nicht als gültige Kennungsnachrichten ausgesendet.
- Beim M10-Sketch müssen Position, Höhe, eine gültige GGA-Fixqualität, Satellitenzahl und Geoidseparation aktuell und gültig sein. Leere oder nicht numerische Geoidwerte werden verworfen. Geschwindigkeit und Kurs sind optional; wenn sie fehlen oder veraltet sind, werden sie als unbekannt codiert. Datum/Zeit ist ebenfalls optional: Ohne gültige UTC-Zeit wird der Zeitstempel als unbekannt übertragen.
- Ein erfolgreiches Hochladen bedeutet nur, dass die Firmware auf dem ESP32 gespeichert wurde. Es bestätigt weder die korrekte Funkübertragung noch eine Zertifizierung oder rechtliche Konformität.

## 8. Signierte OTA-Updates (Vorbereitung)

Die Firmware enthält einen vorbereiteten Update-Endpunkt auf Basis der Signaturprüfung des Arduino-ESP32-Update-Systems. Die Prüfung verwendet RSA-PSS mit SHA-256. Die Firmware-App wird mit einer festen 512-Byte-Signaturzone ausgeliefert; der lokale Build-Assistent erzeugt dieses Format. FC/MAVLink und M10 verwenden getrennte Schlüssel. Ein Image der jeweils anderen Variante wird dadurch nicht akzeptiert.

**Wichtig: Der öffentliche Schlüssel ist im Repository zunächst nur ein gesperrter Platzhalter.** OTA ist in normalen Arduino-IDE-Builds deaktiviert. Es wird erst im signierten Build aktiviert, nachdem ein echter öffentlicher Schlüssel erzeugt und in die jeweilige Firmware eingebettet wurde. Noch keine privaten Schlüssel erzeugen oder in GitHub hochladen.

### Lokales Update-Werkzeug

Voraussetzungen auf dem PC:
- Python 3.10 oder neuer
- Arduino CLI sowie ESP32-Boardpaket von Espressif
- NimBLE-Arduino 2.x; zusätzlich TinyGPSPlus für M10
- Python-Paket: `python -m pip install cryptography`

Start: `python tools/remoteid_update_tool.py`

Das Werkzeug ist für den lokalen PC vorgesehen. Es kann später getrennt je Variante RSA-2048-Schlüsselpaare erzeugen, die Sketches mit `UPDATE_SIGN` bauen und die App-Binärdatei mit RSA-PSS/SHA-256 signieren. Die privaten Schlüssel liegen ausschließlich im lokalen Ordner `keys/` (von Git ausgeschlossen); nur die daraus erzeugten öffentlichen Schlüssel-Header gehören in die Firmware. Die signierten `.bin`-Dateien werden im lokalen Ordner `release/` abgelegt und können anschließend manuell als GitHub-Release-Dateien veröffentlicht werden.

Der ESP32 nimmt signierte Firmware über das Konfigurations-WLAN unter `/update` entgegen. `Update.end()` führt die Signaturprüfung durch, bevor die neue App-Partition aktiviert wird. Ein ungültiges oder unvollständiges Image wird abgelehnt. Secure Boot bleibt deaktiviert; USB-Flashen per Arduino IDE bleibt der normale Entwicklungsweg.

**Grenzen der aktuellen Vorbereitung:** Bis echte Schlüssel erzeugt und eingesetzt sind, funktioniert kein OTA-Update. Die Signatur schützt die Firmwaredatei gegen unautorisierte Änderungen, ersetzt aber weder Secure Boot noch eine Konformitätsbewertung. Ein Anti-Downgrade-Schutz und ein automatischer GitHub-Release-Upload sind nicht Bestandteil dieser ersten Stufe.

## 9. Häufige Probleme und erste Prüfungen

**„NimBLEDevice.h: No such file or directory“**
- NimBLE-Arduino von h2zero im Bibliotheksverwalter installieren.
- Prüfen, ob die Bibliothek in der IDE unter „Installiert“ erscheint.

**„TinyGPS++.h: No such file or directory“**
- Nur bei der M10-Variante: TinyGPSPlus von Mikal Hart installieren.

**Kein ESP32C3 Dev Module in der Boardliste**
- ESP32-Boardpaket von Espressif Systems im Boardverwalter installieren.
- IDE danach neu starten.

**Kein Port sichtbar / Upload-Verbindungsfehler**
- USB-Datenkabel statt reines Ladekabel verwenden.
- Anderen USB-Port bzw. passenden USB-UART-Treiber prüfen.
- BOOT/RESET-Sequenz wie oben versuchen.

**Hotspot sichtbar, aber die Konfigurationsseite öffnet nicht**
- Mit dem WLAN des ESP32-C3 verbunden bleiben; mobile Daten bzw. automatischen WLAN-Wechsel testweise deaktivieren.
- Adresse exakt als `http://192.168.0.1` (ohne HTTPS) eingeben.
- Prüfen, ob das Smartphone eine IP-Adresse aus dem Netz `192.168.0.x` erhalten hat.

**M10 liefert keinen GPS-Fix**
- GPS-Antenne mit freier Sicht zum Himmel platzieren und dem Empfänger Zeit für einen Fix geben.
- TX des M10 muss mit GPIO20/RX des ESP32-C3 verbunden sein; gemeinsame Masse ist erforderlich.
- Baudrate des M10 prüfen: Der Sketch erwartet 9600 Baud.
- Ohne gültige Position, Fixqualität und Geoidseparation wird keine Location-Nachricht gesendet.

**FC/MAVLink liefert keine GPS-Daten**
- TX des Flight Controllers mit GPIO20/RX verbinden und GND gemeinsam führen.
- UART auf 57600 Baud und MAVLink 2 prüfen.
- Sicherstellen, dass `GPS_RAW_INT` inklusive gültigem ellipsoidischem Höhen-Erweiterungsfeld ausgegeben wird. MSL-Höhe nicht ungeprüft als Ellipsoid-Höhe verwenden.

**Kompilierfehler nach Bibliotheksupdate**
- In der Ausgabe die erste echte `error:`-Zeile suchen; nachfolgende Meldungen sind oft nur Folgefehler.
- ESP32-Boardpaket und NimBLE-Arduino-Version notieren, damit der Fehler reproduzierbar ist.
