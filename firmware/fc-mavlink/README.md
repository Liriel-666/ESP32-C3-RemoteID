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

UART: 57600 Baud. ESP32-TX bleibt unverbunden. Der Flight Controller muss MAVLink 2 `GPS_RAW_INT` ausgeben. Für die Location-Nachricht verlangt der Sketch das MAVLink-2-Erweiterungsfeld `alt_ellipsoid`; ohne dieses Feld wird keine Location-Nachricht ausgesendet. Die serielle Diagnose zeigt `mavlen`, `ellipsoid`, `alt_msl_mm` und `alt_ellipsoid_mm`. Damit lässt sich erkennen, ob die Erweiterung tatsächlich ankommt. **Wichtig:** Das Vorhandensein des Feldes beweist nicht, dass der Flight Controller den korrekten Höhenbezug liefert. Den Höhenwert mit der GPS-Dokumentation bzw. einer unabhängigen Messung abgleichen; MSL nicht ungeprüft als Ellipsoid-Höhe behandeln.

## BLE

Diese Arduino-Version verwendet BLE Legacy Advertising auf 1M PHY. Extended Advertising/Coded PHY ist hier nicht aktiviert. Der Sketch fordert 9 dBm an und gibt Erfolg sowie den vom BLE-Stack gemeldeten tatsächlichen Werbe-Sendewert im seriellen Monitor aus. Die tatsächliche Empfangsreichweite muss am konkreten Board geprüft werden.

Betreiber-ID und interne Gerätekennung bleiben absichtlich leer. Basic ID und Operator ID werden deshalb unterdrückt. Location und System können bei gültigem GPS-Fix und gesetztem Home weiterhin ausgesendet werden.

Der Sketch bleibt ein experimenteller Prototyp. Kompilieren und Hochladen sind keine Hardware-, Funk- oder Konformitätsprüfung.
