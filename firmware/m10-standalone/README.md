# M10 Standalone

> **EXPERIMENTELL — NICHT ZERTIFIZIERT**
>
> Dieser Sketch ist ausschließlich experimentelle Entwicklungssoftware. Er ist kein zertifiziertes, zugelassenes oder als EU-konform bewertetes Remote-ID-System. Für dieses Projekt liegen keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung vor. Weder der Sketch noch seine BLE-Aussendungen dürfen als Nachweis einer Zertifizierung, Zulassung oder rechtlichen Konformität dargestellt oder verwendet werden. Ein empfangbares/dekodierbares OpenDroneID-Signal beweist keine Zertifizierung. Verwendung und Prüfung erfolgen eigenverantwortlich.

Sketch: `remoteid_m10_standalone.ino`

## Funktion und Anschluss

- ESP32-C3 liest NMEA direkt vom u-blox-M10-GPS; keine Verbindung zum DJI-Flugcontroller.
- UART: 9600 Baud (an die tatsächliche GPS-Konfiguration anpassen).
- GPS TX -> ESP32-C3 GPIO20 (RX).
- ESP32-C3 GPIO21 (TX) -> GPS RX, falls GPS-Konfiguration über UART benötigt wird.
- Gemeinsame Masse erforderlich.
- Datum und UTC-Zeit stammen aus NMEA (typischerweise RMC).
- Geschwindigkeit und Kurs über Grund müssen aktuell aus RMC verfügbar sein.
- Die geodätische Höhe wird als GGA-MSL-Höhe plus GGA-Geoidseparation (Feld 11) berechnet. Der Sketch akzeptiert mehrere übliche u-blox-Talker-IDs (GP/GN/GA/GB/GL). Ohne aktuelle Geoidseparation wird keine Location-Nachricht gesendet.
- Location-Nachrichten beginnen erst nach Setzen des Startpunkts; Höhe relativ zum Startpunkt wird aus der geodätischen Höhe berechnet.

## BLE

Zwei Advertising-Sets senden dieselbe OpenDroneID-Nachricht:
- Set 0: Legacy Advertising auf 1M PHY.
- Set 1: Extended Advertising auf Coded PHY.

Beide Sets sind nicht verbindbar und nicht scannbar. Die Extended-Advertising-Funktion und mindestens zwei Advertising-Sets sind in `sdkconfig.defaults` aktiviert. Die Firmware wählt Coded PHY, bietet über die verwendete öffentliche NimBLE-API jedoch keine separate Einstellung oder Rückmeldung zur S=8-Codierung. Empfang und tatsächliche Codierung müssen daher mit geeigneter Hardware geprüft werden.

## Build und Bibliotheken

Voraussetzungen: ESP-IDF 5.5.2; der Component Manager lädt anhand von `main/idf_component.yml`:

- Arduino-ESP32 3.3.7 als ESP-IDF-Komponente.
- `h2zero/esp-nimble-cpp` 2.6.0 für BLE; NimBLE-Arduino wird in diesem Build nicht verwendet.
- `cinderblocks/esp_tinygpsplusplus` 1.1.1 als ESP-IDF-Port von TinyGPS++.

```sh
cd firmware/m10-standalone
idf.py set-target esp32c3
idf.py build
idf.py -p PORT flash monitor
```

GPIO21 ist initialisiert, sendet aber derzeit keine GPS-Konfigurationsbefehle.

Der Sketch ist ein Prototyp. Vor Verwendung müssen NMEA-Ausgabe, Geoidseparation, Datum/Zeit, Geschwindigkeit, Kurs, Höhenbezug, beide BLE-Advertising-Sets und alle OpenDroneID-Felder am konkreten GPS-Modul geprüft werden. Es wird keine Aussage über Zertifizierung oder EU-Konformität getroffen.
