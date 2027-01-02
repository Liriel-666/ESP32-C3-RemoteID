# ESP32-C3 Remote ID

> **EXPERIMENTELLES PROJEKT — NICHT ZERTIFIZIERT**
>
> Dieses Repository enthält ausschließlich experimentelle Entwicklungs-Firmware und Hardwarekonzepte. Es handelt sich **nicht um ein EU-zertifiziertes oder anderweitig zertifiziertes Remote-ID-Produkt**. Es wurde keine Konformitätsbewertung durchgeführt; es gibt für dieses Projekt keine EU-Konformitätserklärung und keine CE-Kennzeichnung. Weder Repository-Name, Code, Dokumentation, BLE-Sendungen noch Beispielkonfigurationen behaupten oder suggerieren eine Zertifizierung, Zulassung oder rechtliche Konformität.
>
> Das Projekt dient Entwicklung, Lernen und kontrollierten Tests. Es darf nicht als zertifiziertes, zugelassenes, konformes oder rechtlich ausreichendes Remote-ID-System dargestellt, beworben, gekennzeichnet oder als solches verwendet werden. Dass ein Empfänger OpenDroneID-Daten anzeigt, ist kein Nachweis für Zertifizierung oder Konformität des Senders. Vor jeder realen Nutzung müssen die geltenden luftfahrtrechtlichen, funkrechtlichen und produktsicherheitsrechtlichen Anforderungen eigenständig geprüft werden. Eine Garantie, dass die Implementierung EU-UAS- oder Produktanforderungen erfüllt, wird ausdrücklich nicht gegeben.

Zwei getrennte ESP32-C3-Prototypen zur experimentellen Erprobung von Direct Remote ID:

- **FC/MAVLink**: GPS-Daten vom Betaflight-Flight-Controller.
- **M10 Standalone**: GPS-Daten direkt von einem u-blox-M10-Empfänger; keine Verbindung zum DJI-Flugcontroller.

## Auf einen Blick: zwei getrennte Datenwege

Das Diagramm zeigt nur die jeweilige Datenquelle und den Signalweg. Beide Varianten laufen auf einem eigenen ESP32-C3 und verwenden BLE Legacy Advertising sowie nach Ende des Konfigurationsfensters zusätzlich Wi-Fi Beacon Remote ID.

```mermaid
flowchart LR
  subgraph FC["Variante A · FC/MAVLink"]
    A["Flight Controller<br/>GPS + MAVLink 2"] -->|"UART · 57600 Baud"| B["ESP32-C3<br/>FC-Firmware"]
  end
  subgraph M10["Variante B · M10 Standalone"]
    C["u-blox M10 GPS<br/>NMEA / UART"] -->|"UART · 9600 Baud"| D["ESP32-C3<br/>M10-Firmware"]
  end
  B --> E["OpenDroneID<br/>BLE Legacy Advertising · 1M PHY"]
  D --> E
  B --> G["OpenDroneID<br/>Wi-Fi Beacon · ASTM Message Pack"]
  D --> G
  E --> F["BLE-Empfänger / Scanner"]
  G --> H["Wi-Fi-Remote-ID-Empfänger / Scanner"]
```

## Projektstatus und klare Abgrenzung

- Ausschließlich experimenteller Prototyp; keine zertifizierte oder zugelassene Lösung.
- Keine EU-Konformitätsbewertung, keine EU-Konformitätserklärung und keine CE-Kennzeichnung für dieses Projekt.
- Keine Behauptung, dass die Firmware die Delegierte Verordnung (EU) 2019/945, die Durchführungsverordnung (EU) 2019/947 oder andere Vorschriften vollständig erfüllt.
- Ein technisch dekodierbares OpenDroneID-BLE-Signal ist kein Nachweis für Zertifizierung oder Konformität.

### Funktions- und Teststatus

| Bereich | FC/MAVLink | M10 Standalone |
|---|---|---|
| Arduino-IDE-Sketch | Vorhanden | Vorhanden |
| GPS-Datenquelle | MAVLink 2 / `GPS_RAW_INT` | u-blox M10 / NMEA |
| BLE Legacy Advertising | Implementiert | Implementiert |
| Konfigurations-Hotspot | Implementiert, Captive Portal, automatischer Wechsel | Implementiert, Captive Portal, automatischer Wechsel |
| Wi-Fi Beacon Remote ID | Implementiert, Hardwaretest offen | Implementiert, Hardwaretest offen |
| Kennungen | Absichtlich leer | Absichtlich leer |
| OpenDroneID-Status | Aus MAVLink-HEARTBEAT (Armed) abgeleitet | Fest „undeclared“ (keine Armed-Quelle) |
| Status-LED | Optional, GPIO4 | Optional, GPIO4 |
| Software-Watchdog | Implementiert | Implementiert |
| OTA-Update | Signierter Build mit eingebettetem Prüfschlüssel vorbereitet; Hardwaretest offen | Signierter Build mit eingebettetem Prüfschlüssel vorbereitet; Hardwaretest offen |
| Hardware-/Flugtest | Noch separat zu prüfen | Noch separat zu prüfen |

Die Tabelle beschreibt den Softwarestand, keine Freigabe für den Flugbetrieb und keinen Konformitätsnachweis. Ein erfolgreicher CI-Build ersetzt keinen Test mit der tatsächlichen Hardware.

## Arduino IDE – Installation und Upload

Die beiden Sketches sind für den normalen Arduino-IDE-Workflow vorgesehen. **ESP-IDF oder CMake werden dafür nicht benötigt.**

Die Schritt-für-Schritt-Anleitung enthält:
- benötigte Software und Bibliotheken,
- ESP32-C3-Boardeinstellungen,
- Sketch-Ordner vorbereiten,
- Kompilieren und Upload per USB,
- Verdrahtung beider Varianten,
- häufige Compile- und Upload-Probleme.

**[Zur Schritt-für-Schritt-Anleitung: Arduino IDE und ESP32-C3](docs/arduino-setup.md)**

### Benötigte Komponenten

| Komponente | FC/MAVLink | M10 Standalone |
|---|---:|---:|
| ESP32-C3-Board + USB-Datenkabel | Ja | Ja |
| Flight Controller mit GPS und MAVLink-2-Ausgabe | Ja | Nein |
| u-blox-M10-GPS-Modul mit UART/NMEA | Nein | Ja |
| Arduino IDE 2.x | Ja | Ja |
| ESP32-Boardpaket von Espressif Systems | Ja | Ja |
| NimBLE-Arduino 2.x (h2zero) | Ja | Ja |
| TinyGPSPlus (Mikal Hart) | Nein | Ja |

Boardauswahl: **ESP32C3 Dev Module**. USB CDC On Boot: **Enabled**. Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**. Diese Einstellung ist für beide Sketches erforderlich; die CI verwendet dieselbe Partitionierung. Für den Betrieb muss die Versorgung zum konkreten ESP32-C3- und GPS-Board passen; Spannung und Logikpegel vor dem Anschluss anhand der jeweiligen Board-Dokumentation prüfen.

### Flash-Partitionierung

Das Standard-Partitionsschema stellt nur rund 1,25 MiB für die App bereit. Das ist bei 4 MB physischem Flash unnötig knapp. Das Schema **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)** stellt pro OTA-App-Slot 1.966.080 Byte bereit und erhält zwei App-Slots für OTA. Die Firmware belegt dadurch nicht weniger tatsächlichen Flash; sie erhält aber deutlich mehr Platz innerhalb der App-Partition. NVS für die gespeicherten Einstellungen bleibt erhalten. Der Sketch verwendet kein SPIFFS-Dateisystem.

## WLAN-Konfiguration

Beim Start öffnet der ESP32-C3 einen passwortgeschützten Konfigurations-Hotspot. Die SSIDs sind `Remote ID EU ESP32 FC` (FC-Version) und `Remote ID EU ESP32 M10` (M10-Version). Mit dem Smartphone verbinden und im Browser **http://192.168.0.1** öffnen.

### Vorschau des Webmenüs

![Vorschau des kompakten Remote-ID-Konfigurationsmenüs](docs/assets/config-menu.svg)

Die Vorschau zeigt die gemeinsame Grundansicht mit beiden ID-Feldern und dem Schalter für die optionale Systemnachricht. Der Schalter ist nur für tatsächlich optionale Nachrichten gedacht; GPS, Location und notwendige Kennungsnachrichten bleiben aktiv.

- Ohne verbundenes WLAN-Gerät schaltet sich der Hotspot nach drei Minuten ab.
- Sobald mindestens ein Gerät verbunden ist, bleibt der Hotspot aktiv.
- Wird die Verbindung des letzten Geräts getrennt, wird der Hotspot sofort und ohne Nachfrist abgeschaltet.
- Das kompakte Webmenü erlaubt das Ändern von Remote-ID und Betreiber-ID sowie das Abschalten der optionalen Systemnachricht. Einstellungen werden im ESP32-NVS gespeichert.
- GPS, Location und Kennungsnachrichten werden nicht über optionale Schalter deaktiviert. Leere Kennungen bleiben zulässig und werden nicht ausgesendet.
- Beide bestehenden Firmwarevarianten erzeugen die Systemnachricht aus GPS/Home-Daten; deshalb gibt es diesen Schalter in beiden. FC-spezifische Zusatzdaten, die es im aktuellen Sketch noch nicht gibt, werden nicht vorgetäuscht oder in die M10-Version eingebaut.
- Das Standard-WLAN-Passwort lautet `Remote ID` (9 Zeichen). Es kann direkt im jeweiligen Webmenü unter **WLAN-Passwort** geändert werden. Ein leeres Passwortfeld lässt das bisherige Passwort unverändert. Ein neu gespeichertes Passwort wird beim nächsten Start des Hotspots aktiv und dauerhaft im ESP32-NVS gespeichert. FC- und M10-Gerät verwalten ihre Passwörter unabhängig voneinander. Das Repository ist öffentlich; ändere das Standardpasswort vor einem produktiven Einsatz.

Nach Ende des Konfigurationsfensters schaltet der ESP32-C3 den Hotspot ab und startet Wi-Fi Beacon Remote ID. Die WLAN-Beacons enthalten ein ASTM/OpenDroneID Message Pack (OUI FA:0B:BC, Typ 0x0D) mit denselben verfügbaren 25-Byte-OpenDroneID-Nachrichten wie BLE. BLE läuft währenddessen weiter. Der ESP32-C3 teilt sich die Funkhardware für WLAN und BLE; beide Funkwege werden zeitlich koordiniert und können sich in ihrer Sendeleistung bzw. Paketlatenz beeinflussen. Die WLAN-Beacon-Aussendung nutzt 2,4 GHz auf Kanal 6 mit 100 TU Beacon-Intervall (102,4 ms); der Message-Pack-Inhalt wird mindestens einmal pro Sekunde aktualisiert. Hardware-Empfang und Koexistenz sind noch zu testen.

Beim Verbinden mit dem Hotspot öffnet sich die Konfigurationsseite auf vielen Geräten automatisch (Captive Portal, per DNS-Umleitung auf 192.168.0.1). Falls nicht, http://192.168.0.1 manuell im Browser öffnen.

## Status-LED und Watchdog

Beide Firmwarevarianten unterstützen eine optionale externe Status-LED (Blinkmuster für Konfig-WLAN, GPS-Fix und aktives Senden) sowie einen Software-Watchdog, der die Hauptschleife überwacht und bei einem Hänger automatisch neu startet. Details und Verdrahtung: [Hardware und Anschluss](docs/hardware-and-wiring.md).

## Funkübertragung

Die Arduino-Version verwendet **BLE Legacy Advertising auf 1M PHY** und nach dem Konfigurationsfenster zusätzlich **OpenDroneID Wi-Fi Beacon Transport** (ASTM Vendor IE mit OUI `FA:0B:BC`, Typ `0x0D`, Message-Pack-Header `0xF2`). Extended Advertising, Coded PHY und Wi-Fi NAN sind nicht aktiviert.

Die Reichweite hängt von ESP32-C3-Modul, Antenne, Einbaulage, Sendeleistung, Empfänger und Umgebung ab. Es wird keine bestimmte Reichweite zugesichert.

## Firmware-Varianten

- [FC / Betaflight MAVLink](firmware/fc-mavlink/README.md)
- [M10 Standalone](firmware/m10-standalone/README.md)

## Weitere Dokumentation

- [Hardware und Anschluss](docs/hardware-and-wiring.md)
- [Protokollstand und bekannte Grenzen](docs/protocol-and-limitations.md)
- [BLE-Mitschnitt und Rohdatenprüfung](docs/ble-capture-and-validation.md)

## BLE-Mitschnitt

Für eine unabhängige Diagnose der tatsächlich empfangenen BLE-Service-Data-Anzeigen gibt es ein passives Python-Werkzeug. Es zeichnet Rohdaten, RSSI und Wiederholungsabstände auf. Installation und Aufruf stehen in der [Anleitung zum BLE-Mitschnitt](docs/ble-capture-and-validation.md). Das Werkzeug ist kein vollständiger OpenDroneID-Decoder und kein Konformitätsnachweis.

## Betreiber- und Gerätekennungen

Die Felder für Betreiber-ID und interne Gerätekennung bleiben in den Sketches absichtlich leer. Deshalb werden **Basic ID und Operator ID unterdrückt**. **Location- und System-Nachrichten können trotzdem gesendet werden**, sobald GPS und Home gültig sind. Keine persönlichen Registrierungsdaten in ein öffentliches Repository committen. Eine intern vergebene Kennung ist nicht automatisch eine ANSI/CTA-2063-A-Seriennummer.

## Umfang der übertragenen Daten

Es werden keine zusätzlichen herstellerspezifischen BLE-Daten wie Flugmodus, Akkustand, Satellitenzahl oder GPS-Qualitätswerte übertragen. Der Funkumfang beschränkt sich auf OpenDroneID-Nachrichten. Basic ID und Operator ID werden bei leeren Kennungen nicht gesendet; Location und System bleiben bei gültigem GPS/Home aktiv.

## Signierte Firmware-Updates

Für beide Varianten sind inzwischen getrennte echte RSA-2048-Public-Keys in `firmware/fc-mavlink/ota_public_key.h` und `firmware/m10-standalone/ota_public_key.h` eingebettet. Die passenden privaten Schlüssel bleiben ausschließlich lokal. Der Update-Endpunkt wird nur in einem signierten Firmware-Build aktiviert, der mit `UPDATE_SIGN` und `REMOTEID_OTA_PUBLIC_KEY_READY=1` kompiliert wird.

**Wichtig zur Unterscheidung:** Ein normaler Build direkt aus der Arduino IDE setzt diese Build-Flags nicht; darin bleibt der OTA-Endpunkt deaktiviert. Das lokale Werkzeug `tools/remoteid_update_tool.py` baut und signiert die jeweilige App mit dem passenden privaten Schlüssel. Im signierten Build ist der Update-Endpunkt über das Konfigurations-WLAN unter `http://192.168.0.1/update` erreichbar. Ungültige oder unvollständige Signaturen sollen abgewiesen werden.

Private Schlüssel niemals committen, in Dropbox öffentlich teilen oder als Release hochladen. Signierte Firmware-Dateien können nach Prüfung manuell als Assets eines öffentlichen GitHub Releases bereitgestellt werden. Secure Boot bleibt deaktiviert. Der praktische OTA-Ablauf, die Schlüsselzuordnung und das Verhalten bei falscher Signatur sind noch nicht mit ESP32-Hardware getestet; es gibt daher noch keine freigegebene OTA-Release-Datei.

Details und Voraussetzungen: [Signierte OTA-Updates in der Arduino-Anleitung](docs/arduino-setup.md#8-signierte-ota-updates).

## Build- und Teststatus

GitHub-Actions-Lauf [#117](https://github.com/Liriel-666/ESP32-C3-RemoteID/actions/runs/52848208026) wurde erfolgreich abgeschlossen. Beide Firmwarevarianten wurden mit den OTA-Build-Flags und den jeweiligen eingebetteten Public-Key-Headern kompiliert. Auch die Python-Syntaxprüfung und die OpenDroneID-Decoder-Tests waren erfolgreich.

Der CI-Build bestätigt die Kompilierbarkeit des signierten Firmwarepfads, aber **nicht** die kryptografische Zuordnung zu den lokal verwahrten Private Keys, die Installation auf echter Hardware oder einen erfolgreichen OTA-Transfer. Ein Hardwaretest steht noch aus. Ein erfolgreicher Compile ist außerdem kein Nachweis für korrekte GPS-Daten im Einbauzustand, tatsächliche Funkübertragung, Reichweite, Zertifizierung oder EU-Konformität.
