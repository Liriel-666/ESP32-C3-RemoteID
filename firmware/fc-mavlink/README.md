# FC / Betaflight MAVLink

> **EXPERIMENTELL — NICHT ZERTIFIZIERT.** Keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung. Ein empfangbares OpenDroneID-Signal ist kein Nachweis einer Zertifizierung oder rechtlichen Konformität.

Sketch: `remoteid_fc_mavlink.ino`

## Arduino IDE

Benötigt:
- Arduino IDE 2.x
- ESP32-Boardpaket **esp32 by Espressif Systems**
- Bibliothek **NimBLE-Arduino** von h2zero, Version 2.x

TinyGPSPlus ist für diese Variante nicht erforderlich.

### Einstellungen
- Board: **ESP32C3 Dev Module**
- USB CDC On Boot: **Enabled**
- Port: den angeschlossenen ESP32-C3 auswählen

Die Hauptdatei muss in einem gleichnamigen Sketch-Ordner liegen:

```
remoteid_fc_mavlink/
└── remoteid_fc_mavlink.ino
```

Danach in der Arduino IDE **Überprüfen** und anschließend **Hochladen** auswählen. Die vollständige Schritt-für-Schritt-Anleitung steht in [Arduino IDE: Installation und Upload](../../docs/arduino-setup.md).

## Anschluss und Datenquelle

| Flight Controller | ESP32-C3 |
|---|---|
| TX1 | GPIO20 (RX) |
| GND | GND |

UART: 57600 Baud. ESP32-TX bleibt unverbunden. Der Flight Controller muss MAVLink 2 `GPS_RAW_INT` ausgeben. Für die geodätische Höhe wird das MAVLink-2-Erweiterungsfeld `alt_ellipsoid` benötigt. Ohne gültige Daten wird keine Location-Nachricht ausgesendet.

## BLE

Diese Arduino-Version verwendet BLE Legacy Advertising auf 1M PHY. Extended Advertising/Coded PHY ist hier nicht aktiviert. Die Sendeleistung und tatsächliche Empfangsreichweite müssen am konkreten Board geprüft werden.

Betreiber-ID und interne Gerätekennung bleiben absichtlich leer. Deshalb werden Basic ID und Operator ID nicht als gültige Kennungsnachrichten ausgesendet.

Der Sketch bleibt ein experimenteller Prototyp. Kompilieren und Hochladen sind keine Hardware-, Funk- oder Konformitätsprüfung.
