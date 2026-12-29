# Hardware und Anschluss

## ESP32-C3 / FC-MAVLink
| Verbindung | Anschluss |
|---|---|
| Flight Controller TX1 | ESP32-C3 GPIO20 (RX) |
| GND | GND |
| ESP32-C3 TX | nicht verbunden |

UART: 57600 Baud. Die FC-Seite muss MAVLink auf dem verwendeten UART ausgeben.

## ESP32-C3 / u-blox M10 Standalone
| Verbindung | Anschluss |
|---|---|
| M10 TX | ESP32-C3 GPIO20 (RX) |
| M10 RX | ESP32-C3 GPIO21 (TX), optional |
| GND | GND |

UART: 9600 Baud als im Sketch eingestellter Ausgangswert. Tatsächliche Baudrate und Logikpegel des GPS-Boards prüfen. Keine Versorgungsspannung allein anhand der Bezeichnung des GPS-Moduls annehmen.

## Hinweise
- Gemeinsame Masse ist für UART erforderlich.
- GPIO-Zuordnung vor dem Verdrahten am konkreten ESP32-C3-Board prüfen.
- Antennen-/GPS-Empfang und BLE-Sendeverhalten separat testen.
