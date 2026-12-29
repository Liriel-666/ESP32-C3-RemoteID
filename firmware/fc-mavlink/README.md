# FC / Betaflight MAVLink

Sketch: `remoteid_fc_mavlink.ino`

- ESP32-C3 empfängt MAVLink von Betaflight.
- UART: 57600 Baud.
- Verdrahtung: FC TX1 -> ESP32-C3 GPIO20 (RX), gemeinsame Masse.
- ESP32-TX ist nicht verbunden.
- Erwartete Nutzdaten: MAVLink `GPS_RAW_INT`.

Konfiguration und Telemetrieausgabe müssen zur verwendeten Betaflight-Version und zum UART passen. Der Sketch ist ein Prototyp; Parser, Datenalter, Koordinaten-/Höhenbezug und jedes OpenDroneID-Feld müssen vor Nutzung getestet werden.

Bibliothek: NimBLE-Arduino 2.x.
