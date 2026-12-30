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

## Optionale Status-LED (beide Varianten)
Viele ESP32-C3-SuperMini-Boards haben keine eigene, frei nutzbare LED. Eine externe LED ist optional, aber hilfreich, um den Status ohne angeschlossenen Laptop zu sehen.

| Verbindung | Anschluss |
|---|---|
| GPIO4 | Vorwiderstand (ca. 470 Ω) → LED-Anode |
| LED-Kathode | GND |

Blinkmuster (`STATUS_LED_PIN`, Konstante im Sketch):
| Zustand | Muster |
|---|---|
| Konfigurations-WLAN aktiv | sehr schnelles Blinken |
| Gültige Position wird gesendet | Dauerlicht |
| Home gesetzt, Fix aktuell verloren | mittleres Blinken |
| GPS-Fix vorhanden, Home noch nicht gesetzt | langsameres Blinken |
| Noch kein GPS-Fix | sehr langsames Blinken |

Ohne angeschlossene LED hat der Pin keine sichtbare Wirkung und beeinträchtigt die übrige Funktion nicht.

## Hinweise
- Gemeinsame Masse ist für UART erforderlich.
- GPIO-Zuordnung vor dem Verdrahten am konkreten ESP32-C3-Board prüfen.
- Antennen-/GPS-Empfang und BLE-Sendeverhalten separat testen.
- Beide Sketches enthalten einen Software-Watchdog (`esp_task_wdt`), der nur die Hauptschleife überwacht: Bleibt sie länger als 15 s hängen, startet der ESP32-C3 automatisch neu.
