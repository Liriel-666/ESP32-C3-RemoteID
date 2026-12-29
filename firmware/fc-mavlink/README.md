# FC / Betaflight MAVLink

> **EXPERIMENTELL — NICHT ZERTIFIZIERT**
>
> Dieser Sketch ist ausschließlich experimentelle Entwicklungssoftware. Er ist kein zertifiziertes, zugelassenes oder als EU-konform bewertetes Remote-ID-System. Für dieses Projekt liegen keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung vor. Weder der Sketch noch seine BLE-Aussendungen dürfen als Nachweis einer Zertifizierung, Zulassung oder rechtlichen Konformität dargestellt oder verwendet werden. Ein empfangbares/dekodierbares OpenDroneID-Signal beweist keine Zertifizierung. Verwendung und Prüfung erfolgen eigenverantwortlich.

Sketch: `remoteid_fc_mavlink.ino`

- ESP32-C3 empfängt MAVLink von Betaflight.
- UART: 57600 Baud.
- Verdrahtung: FC TX1 -> ESP32-C3 GPIO20 (RX), gemeinsame Masse.
- ESP32-TX ist nicht verbunden.
- Erwartete Nutzdaten: MAVLink-2 `GPS_RAW_INT`.
- Für die geodätische Höhe wird das Erweiterungsfeld `alt_ellipsoid` benötigt. Ohne dieses Feld wird keine Location-Nachricht ausgesendet; ein pauschaler Geoid-Offset wird nicht verwendet.
- Zeitquelle: `GPS_RAW_INT.time_usec`; akzeptiert werden nur plausible Unix-UTC-Werte aus 2020–2099. Zeit seit Boot wird nicht als UTC interpretiert.
- OpenDroneID Location-Zeit: Zehntelsekunden seit Beginn der UTC-Stunde, einschließlich der Zehntelsekunden aus `time_usec`. System-Zeit: Sekunden seit 2019-01-01 UTC.
- Location-Nachrichten werden erst nach Setzen des Startpunkts und nur mit frischem GNSS-Fix, gültiger geodätischer Höhe sowie gültiger Geschwindigkeit und Kurs ausgesendet.

Konfiguration und Telemetrieausgabe müssen zur verwendeten Betaflight-Version und zum UART passen. Insbesondere muss geprüft werden, ob der konkrete Betaflight-MAVLink-Ausgang das MAVLink-2-Erweiterungsfeld `alt_ellipsoid` tatsächlich liefert.

Bibliothek: NimBLE-Arduino 2.x.

Der Sketch ist ein Prototyp. Build, Parser, GNSS-Datenalter, Höhenbezug, Zeitbasis, BLE-Transport und jedes OpenDroneID-Feld müssen vor Nutzung getestet werden. Es wird keine Aussage über Zertifizierung oder EU-Konformität getroffen.
