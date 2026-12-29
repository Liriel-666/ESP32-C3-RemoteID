# Protokollstand und bekannte Grenzen

> **Experimentell — nicht zertifiziert.** Diese Implementierung ist kein zertifiziertes oder als EU-konform bewertetes Produkt. Es gibt keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung. Ein empfangbares OpenDroneID-Signal ist kein Konformitätsnachweis.

## Übertragungsumfang

Die Firmware soll ausschließlich OpenDroneID-Nachrichten übertragen. Es werden keine zusätzlichen herstellerspezifischen BLE-Felder für Flugmodus, Akkustand, Satellitenzahl oder GPS-Qualitätswerte ergänzt.

Die Betreiber-ID und interne Gerätekennung bleiben in beiden Sketches absichtlich leer. Deshalb werden Basic ID und Operator ID bei leerem Inhalt nicht als gültige Nachrichten ausgesendet. Eine intern gewählte Gerätekennung ist nicht automatisch eine ANSI/CTA-2063-A-Seriennummer.

## BLE-Transport

Die Firmware richtet zwei Advertising-Sets ein, die jeweils dieselbe einzelne OpenDroneID-Nachricht ausstrahlen:

- Legacy Advertising auf LE 1M PHY für die größtmögliche Kompatibilität mit herkömmlichen Smartphone-Scannern.
- Extended Advertising auf LE Coded PHY als zusätzlicher Langstrecken-Empfangsweg für kompatible Scanner.

Die NimBLE-Erweiterung wird über ESP-IDF aktiviert (`CONFIG_BT_NIMBLE_EXT_ADV=y`); für zwei Advertising-Sets wird ein zusätzlicher Advertising-Satz konfiguriert. Coded PHY ist im Build aktiviert. Die genutzte öffentliche NimBLE-API bietet hier keine getrennte Auswahl bzw. Bestätigung von S=8 gegenüber S=2. Die tatsächlich ausgesendete Codierung muss daher mit geeigneter Empfangstechnik verifiziert werden. Nicht jedes Smartphone oder jede App kann Extended Advertising oder Coded PHY empfangen.

Beide Advertising-Sets sind nicht verbindbar und nicht scannbar. Die BLE-Sendeleistung bleibt zunächst auf 9 dBm. Eine Erhöhung muss unter Berücksichtigung von Modul, Antenne, Antennengewinn und zulässiger abgestrahlter Leistung separat bewertet werden.

## Datenquellen und Höhenbezug

### FC / MAVLink

- GPS-Daten stammen aus MAVLink-2 `GPS_RAW_INT`.
- Die geodätische Höhe wird nur aus dem MAVLink-2-Erweiterungsfeld `alt_ellipsoid` übernommen.
- Ohne gültiges Erweiterungsfeld wird keine Location-Nachricht gesendet.
- UTC wird nur aus plausiblen Unix-Zeitwerten in `time_usec` abgeleitet; Boot-Zeit wird nicht als UTC interpretiert.

### M10 Standalone

- Position, Geschwindigkeit, Kurs, Datum und Uhrzeit stammen aus NMEA.
- Geodätische Höhe = GGA-MSL-Höhe + GGA-Geoidseparation.
- Ohne aktuelle Geoidseparation wird keine Location-Nachricht gesendet.
- Der Sketch verwendet den ESP-IDF-Port von TinyGPS++ als Komponente.

## Build-System und Bibliotheken

Beide Varianten verwenden ESP-IDF 5.5.2 mit Arduino-ESP32 3.3.7 als IDF-Komponente. BLE wird mit `h2zero/esp-nimble-cpp` 2.6.0 umgesetzt. Die bisherige Arduino-Bibliothek NimBLE-Arduino gehört nicht mehr zum Build. Die M10-Variante verwendet zusätzlich `cinderblocks/esp_tinygpsplusplus` 1.1.1.

## Noch nicht nachgewiesen

- Erfolgreicher ESP-IDF-Build beider Varianten.
- Korrekte Konfiguration und gleichzeitiger Betrieb beider Advertising-Sets auf dem konkreten ESP32-C3-Modul.
- Tatsächliche PHY-Codierung und Reichweite.
- Empfang mit unterschiedlichen Android- und iOS-Geräten sowie unterschiedlichen Scan-Apps.
- Korrekte Dekodierung und Aktualisierungsrate aller ausgesendeten OpenDroneID-Nachrichten.
- Hardware- und Funkprüfung im eingebauten Zustand.

Diese Liste ist bewusst als offen gekennzeichnet. Es werden keine erfolgreichen Builds, Hardwaretests, Reichweitenmessungen oder Konformitätsnachweise behauptet.
