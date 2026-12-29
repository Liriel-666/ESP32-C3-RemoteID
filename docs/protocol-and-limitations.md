# Protokollstand und bekannte Grenzen

> **Ausschließlich experimenteller Prototyp — nicht zertifiziert.**
>
> Dieses Repository beschreibt keine zertifizierte, zugelassene oder als EU-konform bewertete Remote-ID-Lösung. Es wurde keine Konformitätsbewertung durchgeführt; es gibt für dieses Projekt keine EU-Konformitätserklärung und keine CE-Kennzeichnung. Die Aussendung von OpenDroneID-Nachrichten oder deren erfolgreiche Anzeige in einer Empfangs-App ist kein Zertifizierungs- oder Konformitätsnachweis. Die Software darf nicht als zertifiziert, zugelassen oder rechtskonform beworben, gekennzeichnet oder als solcher Nachweis verwendet werden.

Dieses Repository ist ein Entwicklungsstand, keine zertifizierte Remote-ID-Lösung.

## Übertragungsumfang

Die Firmware sendet keine herstellerspezifischen BLE-Erweiterungen und keine zusätzlichen Telemetriedaten wie Flugmodus, Akku, Satellitenzahl oder GPS-Qualität. Es werden ausschließlich OpenDroneID-Nachrichten verwendet.

Die vorgesehenen Location-Daten umfassen Position, geodätische Höhe (WGS-84 HAE), Höhe relativ zum Startpunkt, Geschwindigkeit über Grund, Kurs über Grund und Zeitstempel. Ein Location-Datensatz wird erst gesendet, wenn ein Startpunkt gesetzt ist und die dafür benötigten GNSS-Werte aktuell und verfügbar sind. Die relative Höhe wird aus der geodätischen Höhe gegenüber diesem Startpunkt berechnet. Fehlende Pflichtwerte werden nicht durch erfundene Ersatzwerte wie Kurs 0° oder eine pauschale Geoid-Korrektur kaschiert.

## Höhenbezug

- **FC/MAVLink:** Die geodätische Höhe wird aus dem MAVLink-2-Erweiterungsfeld `GPS_RAW_INT.alt_ellipsoid` übernommen. Fehlt dieses Feld, sendet die Firmware keine Location-Nachricht. Es wird kein pauschaler Geoid-Offset angenommen.
- **M10/NMEA:** Die geodätische Höhe wird aus GGA-MSL-Höhe plus GGA-Geoidseparation berechnet. Der Sketch wertet dafür das GGA-Feld 11 aus. Ohne frische Geoidseparation wird kein gültiger GNSS-Datensatz angenommen.

## Zeitstempel

- **FC/MAVLink:** `GPS_RAW_INT.time_usec` wird nur als UTC verwendet, wenn der Wert im plausiblen Unix-Zeitbereich liegt. Zeit seit Boot wird nicht als UTC interpretiert. Der Location-Zeitstempel berücksichtigt Zehntelsekunden.
- **M10/NMEA:** Datum und UTC-Zeit stammen aus NMEA (typischerweise RMC); beide müssen gültig und aktuell sein.

## Identifikatoren und Konformität

Die Felder `OPERATOR_ID` und `REMOTE_ID_ID` bleiben absichtlich leer. Deshalb werden Basic-ID- und Operator-ID-Nachrichten bei leerem Inhalt nicht ausgesendet. Eine intern vergebene Kennung ist nicht automatisch eine ANSI/CTA-2063-A-konforme Seriennummer. Keine Betreiber- oder Registrierungsdaten in dieses öffentliche Repository eintragen.

Eine belastbare Konformitätsbewertung erfordert zusätzlich die Prüfung des Betreiber-ID-Formats, einer gültigen und zulässigen Seriennummer, der BLE-Transportkodierung, der Sendeintervalle, der Genauigkeitskennzeichnungen, des tatsächlichen Startpunkt-Verhaltens und der einschlägigen EU-Anforderungen.

## Noch ausstehende Prüfungen

- Arduino-/ESP32-Build beider Sketches.
- Kontrolle der MAVLink-2-Nutzdaten des konkreten Betaflight-Builds, insbesondere `GPS_RAW_INT.alt_ellipsoid` und `time_usec`.
- Kontrolle, dass der M10 GGA-NMEA-Datensatz Geoidseparation enthält und RMC Datum, UTC-Zeit, Geschwindigkeit und Kurs liefert.
- BLE-Aufzeichnung und Dekodierung mit einem unabhängigen OpenDroneID-Empfänger.
- Validierung aller Feldwerte, Zeitstempel, Aktualisierungsraten und Funkparameter.

Bis diese Prüfungen abgeschlossen sind, ist das Projekt ausdrücklich ein nicht zertifizierter Prototyp.
