# M10 Standalone

Sketch: `remoteid_m10_standalone.ino`

- ESP32-C3 liest NMEA direkt vom u-blox-M10-GPS.
- UART: 9600 Baud (an die tatsächliche GPS-Konfiguration anpassen).
- GPS TX -> ESP32-C3 GPIO20 (RX).
- ESP32-C3 GPIO21 (TX) -> GPS RX, falls GPS-Konfiguration über UART benötigt wird.
- Gemeinsame Masse erforderlich.

Bibliotheken:
- NimBLE-Arduino 2.x
- TinyGPSPlus

Der Sketch ist unabhängig vom DJI-Flugcontroller. Das Vorhandensein eines TX-Pins bedeutet nicht, dass aktuell GPS-Konfigurationsbefehle gesendet werden. Höhenbezug, Zeitstempel und alle ausgesendeten Felder sind vor Verwendung zu validieren.
