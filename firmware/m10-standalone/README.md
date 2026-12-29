# M10 Standalone

Sketch: `remoteid_m10_standalone.ino`

- ESP32-C3 liest NMEA direkt vom u-blox-M10-GPS.
- UART: 9600 Baud (an die tatsächliche GPS-Konfiguration anpassen).
- GPS TX -> ESP32-C3 GPIO20 (RX).
- ESP32-C3 GPIO21 (TX) -> GPS RX, falls GPS-Konfiguration über UART benötigt wird.
- Gemeinsame Masse erforderlich.
- Zeitquelle: Datum und UTC-Zeit aus NMEA (TinyGPSPlus `date`/`time`), typischerweise aus RMC oder einem passenden NMEA-Datensatz. Datum und Zeit müssen gültig und aktuell sein.
- OpenDroneID Location-Zeit: Zehntelsekunden seit Beginn der UTC-Stunde. System-Zeit: Sekunden seit 2019-01-01 UTC.

Bibliotheken:
- NimBLE-Arduino 2.x
- TinyGPSPlus

Der Sketch ist unabhängig vom DJI-Flugcontroller. Das Vorhandensein eines TX-Pins bedeutet nicht, dass aktuell GPS-Konfigurationsbefehle gesendet werden. Höhenbezug, Zeitstempel und alle ausgesendeten Felder sind vor Verwendung zu validieren.
