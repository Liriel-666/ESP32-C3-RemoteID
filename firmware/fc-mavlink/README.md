# FC / Betaflight MAVLink

Sketch: `remoteid_fc_mavlink.ino`

- ESP32-C3 empfängt MAVLink von Betaflight.
- UART: 57600 Baud.
- Verdrahtung: FC TX1 -> ESP32-C3 GPIO20 (RX), gemeinsame Masse.
- ESP32-TX ist nicht verbunden.
- Erwartete Nutzdaten: MAVLink `GPS_RAW_INT`.
- Zeitquelle: `GPS_RAW_INT.time_usec`; verwendet wird der Wert nur, wenn er wie Unix-UTC seit 2020 aussieht. MAVLink erlaubt alternativ Zeit seit Boot; solche Werte werden nicht als UTC ausgegeben. Veraltete Zeitwerte werden verworfen.
- OpenDroneID Location-Zeit: Zehntelsekunden seit Beginn der UTC-Stunde. System-Zeit: Sekunden seit 2019-01-01 UTC.

Konfiguration und Telemetrieausgabe müssen zur verwendeten Betaflight-Version und zum UART passen. Der Sketch ist ein Prototyp; Parser, Datenalter, Koordinaten-/Höhenbezug und jedes OpenDroneID-Feld müssen vor Nutzung getestet werden.

Bibliothek: NimBLE-Arduino 2.x.
