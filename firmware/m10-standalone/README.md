# M10 Standalone

> **EXPERIMENTELL — NICHT ZERTIFIZIERT**
>
> Dieser Sketch ist ausschließlich experimentelle Entwicklungssoftware. Er ist kein zertifiziertes, zugelassenes oder als EU-konform bewertetes Remote-ID-System. Für dieses Projekt liegen keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung vor. Weder der Sketch noch seine BLE-Aussendungen dürfen als Nachweis einer Zertifizierung, Zulassung oder rechtlichen Konformität dargestellt oder verwendet werden. Ein empfangbares/dekodierbares OpenDroneID-Signal beweist keine Zertifizierung. Verwendung und Prüfung erfolgen eigenverantwortlich.

Sketch: `remoteid_m10_standalone.ino`

- ESP32-C3 liest NMEA direkt vom u-blox-M10-GPS.
- UART: 9600 Baud (an die tatsächliche GPS-Konfiguration anpassen).
- GPS TX -> ESP32-C3 GPIO20 (RX).
- ESP32-C3 GPIO21 (TX) -> GPS RX, falls GPS-Konfiguration über UART benötigt wird.
- Gemeinsame Masse erforderlich.
- Datum und UTC-Zeit stammen aus NMEA (typischerweise RMC).
- Geschwindigkeit und Kurs über Grund müssen aktuell aus RMC verfügbar sein.
- Die geodätische Höhe wird als GGA-MSL-Höhe plus GGA-Geoidseparation (Feld 11) berechnet. Der Sketch akzeptiert mehrere übliche u-blox-Talker-IDs (GP/GN/GA/GB/GL). Ohne aktuelle Geoidseparation wird keine Location-Nachricht gesendet.
- Location-Nachrichten beginnen erst nach Setzen des Startpunkts; Höhe relativ zum Startpunkt wird aus der geodätischen Höhe berechnet.
- OpenDroneID Location-Zeit: Zehntelsekunden seit Beginn der UTC-Stunde. System-Zeit: Sekunden seit 2019-01-01 UTC.

Bibliotheken:
- NimBLE-Arduino 2.x
- TinyGPSPlus (Mikal Hart)

Der Sketch ist unabhängig vom DJI-Flugcontroller. GPIO21 ist initialisiert, sendet aber derzeit keine GPS-Konfigurationsbefehle.

Der Sketch ist ein Prototyp. Vor Verwendung müssen NMEA-Ausgabe, Geoidseparation, Datum/Zeit, Geschwindigkeit, Kurs, Höhenbezug, BLE-Transport und alle OpenDroneID-Felder am konkreten GPS-Modul geprüft werden. Es wird keine Aussage über Zertifizierung oder EU-Konformität getroffen.
