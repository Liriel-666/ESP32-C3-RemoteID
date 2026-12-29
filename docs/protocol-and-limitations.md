# Protokollstand und bekannte Grenzen

Dieses Repository ist ein Entwicklungsstand, keine zertifizierte Remote-ID-Lösung.

Vor einer belastbaren Konformitätsbewertung sind mindestens zu prüfen:

- korrekte OpenDroneID-Nachrichtenfelder und BLE-Transportkodierung,
- eindeutige und zulässige Basic-ID / Seriennummer,
- Betreiber-ID-Format und gegebenenfalls landesspezifischer Verifizierungscode,
- gültige Zeitstempel und Aktualisierungsraten (FC: MAVLink `GPS_RAW_INT.time_usec` nur bei Unix-UTC-Zeitbasis; M10: NMEA-Datum plus UTC-Zeit),
- GNSS-Höhenbezug (MSL gegenüber WGS84-Höhe über Ellipsoid),
- Genauigkeits- und Unbekannt-Kennzeichnungen,
- Operator-Position und deren Typ,
- EU-Kategorie-/Klassenangaben nur dann, wenn sie tatsächlich zutreffen,
- Funk- und Interoperabilitätstests mit unabhängigen Empfängern.

Eine intern vergebene Kennung wie `RID-C3-0001` ist nicht automatisch eine ANSI/CTA-2063-A-konforme Seriennummer. Keine nicht verifizierten Kategorien, Klassen oder Statuswerte als Tatsachen ausgeben.

Die Felder `OPERATOR_ID` und `REMOTE_ID_ID` bleiben absichtlich leer. Keine Betreiber- oder Registrierungsdaten in dieses öffentliche Repository eintragen.

Derzeit ist kein erfolgreicher Build- oder Luftschnittstellentest dokumentiert.
