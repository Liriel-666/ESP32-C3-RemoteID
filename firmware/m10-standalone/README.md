# M10 Standalone

> **EXPERIMENTELL — NICHT ZERTIFIZIERT.** Keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung. Ein empfangbares OpenDroneID-Signal ist kein Nachweis einer Zertifizierung oder rechtlichen Konformität.

Sketch: `remoteid_m10_standalone.ino`

## Arduino IDE

Benötigt:
- Arduino IDE 2.x
- ESP32-Boardpaket **esp32 by Espressif Systems**
- Bibliothek **NimBLE-Arduino** von h2zero, Version 2.x
- Bibliothek **TinyGPSPlus** von Mikal Hart

### Einstellungen
- Board: **ESP32C3 Dev Module**
- USB CDC On Boot: **Enabled**
- Port: den angeschlossenen ESP32-C3 auswählen

Die Hauptdatei muss in einem gleichnamigen Sketch-Ordner liegen:

```
remoteid_m10_standalone/
└── remoteid_m10_standalone.ino
```

Danach in der Arduino IDE **Überprüfen** und anschließend **Hochladen** auswählen. Die vollständige Schritt-für-Schritt-Anleitung steht in [Arduino IDE: Installation und Upload](../../docs/arduino-setup.md).

## Anschluss und GPS-Daten

| u-blox M10 | ESP32-C3 |
|---|---|
| TX | GPIO20 (RX) |
| RX | GPIO21 (TX), optional |
| GND | GND |

UART: 9600 Baud als Sketch-Standard; tatsächliche GPS-Konfiguration prüfen. GPIO21 ist initialisiert, sendet aktuell aber keine Konfigurationsbefehle. Es besteht keine Verbindung zum DJI-Flugcontroller.

Für eine Location-Nachricht müssen Position, Höhe, GGA-Fixqualität, Satellitenzahl und Geoidseparation aktuell und gültig sein. Die geodätische Höhe wird aus GGA-MSL-Höhe plus GGA-Geoidseparation berechnet. Ohne aktuelle Geoidseparation wird keine Location-Nachricht gesendet.

Datum und UTC-Zeit stammen aus NMEA (typischerweise RMC) und sind optional. Ohne gültige UTC-Zeit wird der Zeitstempel als unbekannt codiert. Geschwindigkeit und Kurs sind ebenfalls optional: Wenn sie fehlen oder veraltet sind, werden die OpenDroneID-Unbekanntwerte übertragen; sie verhindern die Location-Nachricht nicht.

## BLE

Diese Arduino-Version verwendet BLE Legacy Advertising auf 1M PHY. Extended Advertising/Coded PHY ist hier nicht aktiviert. Die Sendeleistung und tatsächliche Empfangsreichweite müssen am konkreten Board geprüft werden.

Betreiber-ID und interne Gerätekennung bleiben absichtlich leer. Deshalb werden Basic ID und Operator ID nicht als gültige Kennungsnachrichten ausgesendet.

Der OpenDroneID-Status in der Location-Nachricht bleibt fest auf `undeclared`: Ohne Flight Controller gibt es keine verlässliche Armed-/Flugphasen-Quelle.

## Status-LED und Watchdog

Optionale externe Status-LED und Software-Watchdog: siehe [Hardware und Anschluss](../../docs/hardware-and-wiring.md).

Der Sketch bleibt ein experimenteller Prototyp. Kompilieren und Hochladen sind keine Hardware-, Funk- oder Konformitätsprüfung.
