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

Das Programm zeigt Zeitstempel, BLE-Adresse, RSSI, Nachrichten-Zähler, dekodierte OpenDroneID-Felder, Zeitabstand und die 25 Nachrichtenbytes als Hexadezimaldaten. Die CSV-Datei enthält zusätzlich die dekodierten Felder als JSON-Spalte.

## Decoderumfang

Der kleine Python-Decoder interpretiert die häufig verwendeten Nachrichten:

- Basic ID: ID-Typ, UA-Typ und UAS-ID
- Location: Status, Höhenbezug, Kurs, Geschwindigkeit, Koordinaten, Höhen, Genauigkeitscodes und Zeitstempel
- System: Betreiber-Standorttyp, Klassifizierung, Position, Gebietsdaten, EU-Kategorie/-Klasse, Höhe und Zeitstempel
- Self-ID und Operator ID: Typ und Textfelder

Authentifizierungsdaten werden derzeit nur als Rohdaten ausgegeben. Die Diagnose prüft Felddekodierung und Datenformat, sie ist **kein vollständiger ASTM-/ASD-STAN-Konformitätsvalidator** und kein Zertifizierungsnachweis.

## Automatisierte Tests

Die Python-Unit-Tests prüfen grundlegende Nachrichtenfelder, unbekannte Werte und die 25-Byte-Nachrichtenlänge:

```bash
python -m unittest discover -s tests -p "test_*.py" -v
```

GitHub Actions führt diese Tests zusätzlich zu den beiden Arduino-Compiles aus.

## Was der Mitschnitt nachweist – und was nicht

- Ein erkannter Datensatz zeigt, dass der PC eine BLE-Service-Data-Anzeige mit der OpenDroneID-Service-UUID und dem erwarteten Marker empfangen hat.
- RSSI ist nur ein relativer Empfangspegel am jeweiligen PC, keine belastbare Reichweitenmessung.
- Die Dekodierung ist eine Diagnosehilfe. Sie validiert nicht alle normativen Regeln, Nachrichtenperioden, Kennungen, Authentifizierung oder EU-Anforderungen.
- Ein PC-Bluetooth-Adapter kann Anzeigen verpassen. Für eine belastbare Funk-/Protokollprüfung sind zusätzlich ein unabhängiger BLE-Sniffer und ein standardspezifischer Decoder sinnvoll.
- Die Wi-Fi-Paketanalyse-Skripte des Referenzprojekts sind für unsere BLE-Firmware nicht geeignet.

## Referenz und Abgrenzung

Die Idee, ausgesendete Pakete mitzuschneiden und zeitlich auszuwerten, ist durch das Projekt [PeterJBurke/esp32-c3-remote-id](https://github.com/PeterJBurke/esp32-c3-remote-id) angeregt. Dessen Sender und Monitor-Skripte basieren auf Wi-Fi-Beacons. Dieses Repository verwendet dagegen BLE Legacy Advertising. Das hier abgelegte Werkzeug ist eine eigenständige BLE-Aufzeichnung und kein übernommener Sendercode.
