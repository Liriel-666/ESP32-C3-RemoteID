# Protokollstand und bekannte Grenzen

> **Experimentell — nicht zertifiziert.** Diese Implementierung ist kein zertifiziertes oder als EU-konform bewertetes Produkt. Es gibt keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung. Ein empfangbares OpenDroneID-Signal ist kein Konformitätsnachweis.

## Übertragungsumfang

Die Firmware soll ausschließlich OpenDroneID-Nachrichten übertragen. Es werden keine zusätzlichen herstellerspezifischen BLE-Felder für Flugmodus, Akkustand, Satellitenzahl oder GPS-Qualitätswerte ergänzt.

Die Betreiber-ID und interne Gerätekennung bleiben in beiden Sketches absichtlich leer. Deshalb werden Basic ID und Operator ID bei leerem Inhalt nicht ausgesendet. **Location- und System-Nachrichten bleiben davon unabhängig** und können bei gültigem GPS-Fix und gesetztem Home gesendet werden. Eine intern gewählte Gerätekennung ist nicht automatisch eine ANSI/CTA-2063-A-Seriennummer.

## WLAN-Konfiguration

Beim Start öffnet der ESP32-C3 einen passwortgeschützten Konfigurations-Hotspot. Die SSIDs sind `Remote ID EU ESP32 FC` (FC-Version) und `Remote ID EU ESP32 M10` (M10-Version). Mit dem Smartphone verbinden und im Browser **http://192.168.0.1** öffnen.

- Ohne verbundenes WLAN-Gerät schaltet sich der Hotspot nach drei Minuten ab.
- Sobald mindestens ein Gerät verbunden ist, bleibt der Hotspot aktiv.
- Wird die Verbindung des letzten Geräts getrennt, wird der Hotspot sofort und ohne Nachfrist abgeschaltet.
- In beiden Fällen (3 Minuten ohne Client oder Trennung des letzten Clients) startet anschließend Wi-Fi Beacon Remote ID; BLE läuft weiter.
- Das kompakte Webmenü erlaubt das Ändern von Remote-ID und Betreiber-ID sowie das Abschalten der optionalen Systemnachricht. Einstellungen werden im ESP32-NVS gespeichert.
- GPS, Location und Kennungsnachrichten werden nicht über optionale Schalter deaktiviert. Leere Kennungen bleiben zulässig und werden nicht ausgesendet.
- Beide bestehenden Firmwarevarianten erzeugen die Systemnachricht aus GPS/Home-Daten; deshalb gibt es diesen Schalter in beiden. FC-spezifische Zusatzdaten, die es im aktuellen Sketch noch nicht gibt, werden nicht vorgetäuscht oder in die M10-Version eingebaut.
- Das WLAN-Passwort wird ausschließlich oben im jeweiligen Sketch unter `WIFI_AP_PASSWORD` eingestellt. Vor dem ersten Upload unbedingt `AENDERN123` durch ein eigenes Passwort mit mindestens acht Zeichen ersetzen. Das Repository ist öffentlich.

Nach dem Konfigurationsfenster sendet WLAN Remote ID über standardisierte 802.11-Beacon-Frames. Das Vendor-Specific Information Element verwendet die ASD-STAN OUI `FA:0B:BC`, den Remote-ID-Typ `0x0D` und einen Message-Pack-Kopf `0xF2`, gefolgt von 25-Byte-OpenDroneID-Nachrichten. Die verfügbaren Basic-ID-, Location-, System- und Operator-ID-Nachrichten werden aus denselben Datenfunktionen wie BLE aufgebaut. Der SoftAP sendet auf 2,4 GHz, Kanal 6, mit explizit gesetztem Beacon-Intervall von 100 TU (102,4 ms). Der OpenDroneID-Message-Pack-Inhalt wird mindestens einmal pro Sekunde aktualisiert; der WLAN-Treiber wiederholt den zuletzt gesetzten Vendor-IE in den dazwischenliegenden Beacons. Wi-Fi NAN wird nicht verwendet.

Der ESP32-C3 teilt sich die Funkhardware für WLAN und BLE. Während des Konfigurationsfensters laufen WLAN-AP und BLE zeitgleich; danach laufen WLAN-Beacons und BLE zeitgleich. Funkzeit wird koordiniert, nicht unabhängig parallel genutzt. Auswirkungen auf BLE-Intervalle, Paketverluste, Stromverbrauch und Reichweite sind noch nicht am Gerät vermessen.

## BLE-Transport

Die Arduino-Version verwendet BLE Legacy Advertising auf LE 1M PHY. Das ist der kompatible Standardweg für möglichst viele Smartphones und BLE-Scan-Apps. Beide Sketches prüfen außerdem den Rückgabewert von `setPower(9)` und melden den vom BLE-Stack gelesenen Werbe-Sendewert im seriellen Monitor. Eine höhere Sendeleistung oder Reichweite wird damit nicht zugesichert.

Extended Advertising und LE Coded PHY sind in dieser Arduino-Version nicht aktiviert. Eine spätere Langstreckenvariante würde einen speziell konfigurierten ESP32-Build und geeignete Empfangstechnik erfordern. Es wird keine bestimmte Reichweite zugesichert.

## Verhalten bei ungültigen GPS-Daten

- Eine Location-Nachricht wird nur bei aktuellen und ausreichend vollständigen GPS-Daten veröffentlicht.
- Wenn die zuletzt ausgesendete Nachricht eine Location-Nachricht war und deren GPS-Daten ungültig oder älter als drei Sekunden werden, stoppt die Firmware das Advertising.
- Das Advertising startet erst wieder, wenn eine neue gültige Nachricht bereitsteht. Andere zulässige Nachrichtentypen können weiterhin gesendet werden.
- Beim FC werden unbekannte Satellitenzahlen (`255`) nicht als gültiger Satellitenfix gewertet. Beim M10 wird zusätzlich das Alter des Satellitenfelds geprüft.

Diese Schutzlogik ist statisch im Quellcode umgesetzt, aber noch nicht am realen Funkmodul getestet.

## Datenquellen und Höhenbezug

### FC / MAVLink

- GPS-Daten stammen aus MAVLink-2 `GPS_RAW_INT`.
- Die geodätische Höhe wird nur aus dem MAVLink-2-Erweiterungsfeld `alt_ellipsoid` übernommen.
- Ohne gültiges Erweiterungsfeld wird keine Location-Nachricht gesendet.
- Die FC-Seriellendiagnose zeigt `mavlen` (GPS_RAW_INT-Payload-Länge), `ellipsoid` (Erweiterungsfeld vorhanden), `alt_msl_mm` und `alt_ellipsoid_mm`. `mavlen` kleiner als 34 bzw. `ellipsoid=0` erklärt, warum Home/Location nicht verfügbar werden.
- Ein vorhandenes `alt_ellipsoid`-Feld ist noch kein Beleg für einen korrekten Höhenbezug. Den Wert mit der GPS-Dokumentation bzw. einer unabhängigen Referenz prüfen; MSL nicht ungeprüft als Ellipsoid-Höhe übernehmen.
- UTC wird nur aus plausiblen Unix-Zeitwerten in `time_usec` abgeleitet; Boot-Zeit wird nicht als UTC interpretiert.

### M10 Standalone

- Position, Geschwindigkeit, Kurs, Datum und Uhrzeit stammen aus NMEA.
- Geodätische Höhe = GGA-MSL-Höhe + GGA-Geoidseparation.
- Ohne aktuelle Geoidseparation wird keine Location-Nachricht gesendet.
- Die M10-Variante verwendet TinyGPSPlus.

## Arduino-Bibliotheken

Beide Varianten verwenden NimBLE-Arduino 2.x. Die M10-Variante benötigt zusätzlich TinyGPSPlus. Installation, Boardauswahl und Upload sind in [Arduino IDE: Installation und Upload](arduino-setup.md) beschrieben.

## Noch nicht nachgewiesen

- Hardwaretest beider Firmwarevarianten auf dem konkreten ESP32-C3-Board.
- Korrekte GPS-/MAVLink-Daten im eingebauten Zustand.
- Empfang mit unterschiedlichen Smartphones und Scan-Apps.
- Unabhängige Dekodierung und Prüfung aller ausgesendeten OpenDroneID-Felder.
- Funkreichweite im tatsächlichen Einbauzustand.

Es werden keine erfolgreichen Hardwaretests, Reichweitenmessungen oder Konformitätsnachweise behauptet.
