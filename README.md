# ESP32-C3 Remote ID

> **EXPERIMENTELLES PROJEKT — NICHT ZERTIFIZIERT**
>
> Dieses Repository enthält ausschließlich experimentelle Entwicklungs-Firmware und Hardwarekonzepte. Es handelt sich **nicht um ein EU-zertifiziertes oder anderweitig zertifiziertes Remote-ID-Produkt**. Es wurde keine Konformitätsbewertung durchgeführt; es gibt für dieses Projekt keine EU-Konformitätserklärung und keine CE-Kennzeichnung. Weder Repository-Name, Code, Dokumentation, BLE-Sendungen noch Beispielkonfigurationen behaupten oder suggerieren eine Zertifizierung, Zulassung oder rechtliche Konformität.
>
> Das Projekt dient Entwicklung, Lernen und kontrollierten Tests. Es darf nicht als zertifiziertes, zugelassenes, konformes oder rechtlich ausreichendes Remote-ID-System dargestellt, beworben, gekennzeichnet oder als solches verwendet werden. Dass ein Empfänger OpenDroneID-Daten anzeigt, ist kein Nachweis für Zertifizierung oder Konformität des Senders. Vor jeder realen Nutzung müssen die geltenden luftfahrtrechtlichen, funkrechtlichen und produktsicherheitsrechtlichen Anforderungen eigenständig geprüft werden. Eine Garantie, dass die Implementierung EU-UAS- oder Produktanforderungen erfüllt, wird ausdrücklich nicht gegeben.

Zwei getrennte ESP32-C3-Prototypen zur experimentellen Erprobung von Direct Remote ID:

- **FC/MAVLink**: GPS-Daten vom Betaflight-Flight-Controller.
- **M10 Standalone**: GPS-Daten direkt von einem u-blox-M10-Empfänger; keine Verbindung zum DJI-Flugcontroller.

## Projektstatus und klare Abgrenzung

- Ausschließlich experimenteller Prototyp; keine zertifizierte oder zugelassene Lösung.
- Keine EU-Konformitätsbewertung, keine EU-Konformitätserklärung und keine CE-Kennzeichnung für dieses Projekt.
- Keine Behauptung, dass die Firmware die Delegierte Verordnung (EU) 2019/945, die Durchführungsverordnung (EU) 2019/947 oder andere Vorschriften vollständig erfüllt.
- Ein technisch dekodierbares OpenDroneID-BLE-Signal ist kein Nachweis für Zertifizierung oder Konformität.
- Die Firmware und die Dokumentation dürfen nicht als Nachweis einer Zulassung oder Konformität verwendet werden.
- Vor einem realen Einsatz sind Hardware, Funkparameter, Protokollfelder und rechtliche Anforderungen unabhängig zu prüfen.

## Funkarchitektur

Die Firmware richtet zwei nicht verbindbare Advertising-Sets ein, die dieselbe OpenDroneID-Nachricht senden:

1. **BLE Legacy 1M** – für möglichst breite Empfangskompatibilität mit Smartphones und üblichen BLE-Scan-Apps.
2. **BLE Extended Advertising mit Coded PHY** – zusätzlicher Empfangsweg für Geräte, die Extended Advertising und Coded PHY unterstützen.

Die Coded-PHY-Auswahl wird über die NimBLE-API als PHY-Auswahl konfiguriert. Eine gesonderte Auswahl bzw. verlässliche Bestätigung von S=8 ist über diese öffentliche API nicht vorgesehen; die tatsächlich verwendete Codierung muss mit geeigneter Empfangstechnik geprüft werden. Smartphones und Apps unterstützen diesen Empfangsweg nicht durchgehend. Die Reichweite hängt von Antenne, Modul, Einbaulage, Sendeleistung, Empfänger und Umgebung ab; eine Reichweite wird nicht zugesichert.

Die aktuelle Sendeleistung bleibt bei 9 dBm. Eine Erhöhung ist erst nach Prüfung des konkreten ESP32-C3-Moduls, Antennengewinns und der zulässigen abgestrahlten Leistung sinnvoll.

## Repository-Struktur

```
firmware/
  fc-mavlink/
    CMakeLists.txt
    sdkconfig.defaults
    main/
      CMakeLists.txt
      idf_component.yml
      main.cpp
    remoteid_fc_mavlink.ino
    README.md
  m10-standalone/
    CMakeLists.txt
    sdkconfig.defaults
    main/
      CMakeLists.txt
      idf_component.yml
      main.cpp
    remoteid_m10_standalone.ino
    README.md
docs/
  hardware-and-wiring.md
  protocol-and-limitations.md
README.md
```

## Firmware-Varianten

### FC / MAVLink
[Sketch, Build und Anschluss](firmware/fc-mavlink/README.md)

### M10 Standalone
[Sketch, Build und Anschluss](firmware/m10-standalone/README.md)

## Build-System und Bibliotheken

Die Projekte werden nicht mehr mit dem Arduino-CLI-Workflow gebaut, sondern mit **ESP-IDF 5.5.2 und Arduino-ESP32 als IDF-Komponente**. Die Arduino-Sketches bleiben weitgehend Arduino-Code.

- Arduino-ESP32-Komponente: 3.3.7
- BLE: `h2zero/esp-nimble-cpp` 2.6.0; die bisherige Arduino-Bibliothek NimBLE-Arduino wird in diesem Build nicht verwendet.
- M10-GPS: `cinderblocks/esp_tinygpsplusplus` 1.1.1.
- ESP-IDF-Komponenten werden über `idf_component.yml` aufgelöst.

Build je Variante aus deren Projektordner (nach Installation/Aktivierung von ESP-IDF 5.5.2):

```sh
idf.py set-target esp32c3
idf.py build
```

Flashen und seriellen Monitor starten:

```sh
idf.py -p PORT flash monitor
```

`PORT` durch den tatsächlichen seriellen Port ersetzen. Die GitHub-Actions bauen beide Varianten separat.

## Betreiber- und Gerätekennungen

Die Felder für Betreiber-ID und interne Gerätekennung bleiben in den Sketches absichtlich leer. Keine persönlichen Registrierungsdaten in ein öffentliches Repository committen. Eine intern vergebene Kennung ist nicht automatisch eine ANSI/CTA-2063-A-Seriennummer.

## Umfang der übertragenen Daten

Es werden keine zusätzlichen herstellerspezifischen BLE-Daten wie Flugmodus, Akkustand, Satellitenzahl oder GPS-Qualitätswerte übertragen. Der Funkumfang beschränkt sich auf OpenDroneID-Nachrichten. Die Kennungsfelder bleiben bis zur bewussten Konfiguration leer.

## Build- und Teststatus

Die Build-Konfiguration und die Dual-Advertising-Implementierung sind im Entwicklungszweig vorbereitet. Ein erfolgreicher ESP-IDF-Build, ein Hardwaretest beider Advertising-Sets, ein Empfangstest mit mehreren Smartphones sowie eine unabhängige Prüfung der ausgesendeten OpenDroneID-Nachrichten sind noch nicht als bestanden dokumentiert. Das Projekt bleibt experimentell und nicht zertifiziert.
