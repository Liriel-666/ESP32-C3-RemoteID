# BLE Remote ID: Mitschnitt und Protokoll-Diagnose

Dieses Prüfwerkzeug ist ein eigenständiger passiver Empfänger für die BLE-Ausgabe unserer ESP32-C3-Sketches. Es übernimmt **nicht** den Wi-Fi-Beacon-Sender oder die Wi-Fi-Monitor-Skripte aus PeterJBurke/esp32-c3-remote-id: Diese gehören zu einem anderen Übertragungsweg und können unsere BLE-Anzeigen nicht prüfen.

## Voraussetzung

- PC mit Bluetooth Low Energy (BLE), eingeschaltetem Bluetooth und aktueller Treiberunterstützung
- Python 3.9 oder neuer
- ESP32-C3 mit einer unserer Arduino-Firmwareversionen
- Firmware und GPS/FC-Eingang wie in [Arduino-Setup](arduino-setup.md) eingerichtet

Installiere die Python-Abhängigkeit:

```bash
python -m pip install bleak
```

## Mitschnitt starten

Im Repository-Ordner:

```bash
python tools/ble_rid_monitor.py --seconds 60 --csv rid-capture.csv
```

Optional auf eine bekannte BLE-Adresse eingrenzen:

```bash
python tools/ble_rid_monitor.py --seconds 120 --address AA:BB:CC:DD:EE:FF --csv rid-capture.csv
```

Das Programm zeigt Zeitstempel, BLE-Adresse, RSSI, Nachrichten-Zähler, dekodierte OpenDroneID-Felder, Zeitabstand und die 25 Nachrichtenbytes als Hexadezimaldaten. Die CSV-Datei enthält die dekodierten Felder zusätzlich als JSON-Spalte.

## BLE-Advertising-Aufbau

Die Firmware verwendet genau eine BLE-Legacy-Advertising-AD-Struktur mit 31 Byte:

| Byte(s) | Wert / Inhalt |
|---|---|
| 0 | `0x1E`: Länge der folgenden AD-Strukturbytes (30) |
| 1 | `0x16`: AD-Typ „Service Data – 16-bit UUID“ |
| 2–3 | `0xFA 0xFF`: Service-UUID `0xFFFA`, Little Endian |
| 4 | `0x0D`: OpenDroneID Service-Data-Marker |
| 5 | Nachrichten-Zähler |
| 6–30 | Eine OpenDroneID-Nachricht mit genau 25 Byte |

Damit gilt: 1 Byte Längenfeld + 30 Byte AD-Struktur = 31 Byte. Das nutzt die maximale Nutzlast eines Legacy-Advertising-Pakets aus. Der Nachrichten-Zähler ist ein Transportfeld und gehört nicht zu den 25 Byte der OpenDroneID-Nachricht.

## OpenDroneID-Nachrichtenfelder

Das erste Byte jeder 25-Byte-Nachricht enthält den Nachrichtentyp im oberen und die Protokollversion im unteren Nibble. Die Firmware setzt für die verwendeten Nachrichten Protokollversion 2.

### Location (Typ 1)

| Nachrichten-Byte | Feld |
|---|---|
| 0 | Typ und Protokollversion |
| 1 | Status in Bits 7–4; Bit 2 Höhenreferenz; Bit 1 Ost/West-Richtungsflag; Bit 0 Geschwindigkeitsmultiplikator; Bit 3 reserviert |
| 2 | Richtung, 0–179 Grad; bei gesetztem Ost/West-Flag werden 180 Grad addiert |
| 3 | Horizontale Geschwindigkeit; 0,25 m/s pro Schritt oder bei gesetztem Multiplikator 63,75 m/s + 0,75 m/s pro Schritt |
| 4 | Vertikale Geschwindigkeit als vorzeichenbehafteter Wert mit 0,5 m/s pro Schritt; 126 bedeutet unbekannt |
| 5–8 | Breitengrad, vorzeichenbehaftete 32-Bit-Zahl, Grad × 10⁷, Little Endian |
| 9–12 | Längengrad, vorzeichenbehaftete 32-Bit-Zahl, Grad × 10⁷, Little Endian |
| 13–14 | Barometrische Höhe, 0,5-m-Schritte mit Offset −1000 m |
| 15–16 | Geodätische Höhe, 0,5-m-Schritte mit Offset −1000 m |
| 17–18 | Höhe relativ zur angegebenen Höhenreferenz, 0,5-m-Schritte mit Offset −1000 m |
| 19 | Horizontale Genauigkeit im unteren, vertikale Genauigkeit im oberen Nibble |
| 20 | Geschwindigkeitsgenauigkeit im unteren, barometrische Höhengenauigkeit im oberen Nibble |
| 21–22 | Zeitstempel in Zehntelsekunden seit Beginn der Stunde |
| 23 | Zeitstempelgenauigkeit im unteren Nibble; oberes Nibble reserviert |
| 24 | Reserviert |

Unbekannte Werte werden gemäß den jeweiligen OpenDroneID-Kodierungen übertragen. Insbesondere wird eine nicht verfügbare horizontale Geschwindigkeit mit 255 und eine unbekannte Richtung mit 361 Grad dargestellt. Ein decodierter Zahlenwert ist deshalb nicht automatisch ein gemessener GPS-Wert.

### System (Typ 4)

| Nachrichten-Byte | Feld |
|---|---|
| 0 | Typ und Protokollversion |
| 1 | Betreiber-Standorttyp in Bits 1–0; Klassifizierung in Bits 4–2; Bits 7–5 reserviert |
| 2–5 | Betreiber-Breitengrad, Grad × 10⁷, Little Endian |
| 6–9 | Betreiber-Längengrad, Grad × 10⁷, Little Endian |
| 10–11 | Anzahl der Luftfahrzeuge im Gebiet |
| 12 | Radius in 10-m-Schritten |
| 13–14 | Gebietsobergrenze, 0,5-m-Schritte mit Offset −1000 m |
| 15–16 | Gebietsuntergrenze, 0,5-m-Schritte mit Offset −1000 m |
| 17 | EU-Kategorie im oberen, EU-Klasse im unteren Nibble |
| 18–19 | Geodätische Betreiberhöhe, 0,5-m-Schritte mit Offset −1000 m |
| 20–23 | Zeitstempel in Sekunden seit 2019-01-01 UTC |
| 24 | Reserviert |

Die übrigen unterstützten Nachrichtentypen sind im Decoder teilweise ausgewertet: Basic ID, Self ID und Operator ID. Authentication und Message Pack werden derzeit nicht semantisch dekodiert.

## Automatisierte Tests

Die Unit-Tests können lokal ausgeführt werden:

```bash
python -m unittest discover -s tests -p "test_*.py" -v
```

GitHub Actions führt diese Tests zusätzlich zu den beiden Arduino-Compiles aus.

## Was der Mitschnitt nachweist – und was nicht

- Ein erkannter Datensatz zeigt, dass der PC eine BLE-Service-Data-Anzeige mit der OpenDroneID-Service-UUID und dem erwarteten Marker empfangen hat.
- RSSI ist nur ein relativer Empfangspegel am jeweiligen PC, keine belastbare Reichweitenmessung.
- Die Tabellen oben dokumentieren die von dieser Firmware verwendeten Bytefelder. Sie ersetzen keine vollständige Prüfung aller normativen Wertebereiche, Nachrichtenperioden, Kennungen, Authentifizierung oder EU-Anforderungen.
- Ein PC-Bluetooth-Adapter kann Anzeigen verpassen. Für eine belastbare Funk-/Protokollprüfung sind zusätzlich ein unabhängiger BLE-Sniffer und ein standardspezifischer Decoder sinnvoll.
- Die Wi-Fi-Paketanalyse-Skripte des Referenzprojekts sind für unsere BLE-Firmware nicht geeignet.

## Referenz und Abgrenzung

Die Feldaufteilung wurde mit den gepackten Nachrichtenstrukturen der [OpenDroneID Core C-Referenzimplementierung](https://github.com/opendroneid/opendroneid-core-c) abgeglichen. Die Idee, ausgesendete Pakete mitzuschneiden und zeitlich auszuwerten, ist durch das Projekt [PeterJBurke/esp32-c3-remote-id](https://github.com/PeterJBurke/esp32-c3-remote-id) angeregt. Dessen Sender und Monitor-Skripte basieren auf Wi-Fi-Beacons. Dieses Repository verwendet dagegen BLE Legacy Advertising. Das hier abgelegte Werkzeug ist eine eigenständige BLE-Aufzeichnung und kein übernommener Sendercode.
