# ESP32-C3 Remote ID

> **EXPERIMENTELLES PROJEKT — NICHT ZERTIFIZIERT**
>
> Dieses Repository enthält ausschließlich experimentelle Entwicklungs-Firmware und Hardwarekonzepte. Es handelt sich **nicht um ein EU-zertifiziertes oder anderweitig zertifiziertes Remote-ID-Produkt**. Es wurde keine Konformitätsbewertung durchgeführt; es gibt für dieses Projekt keine EU-Konformitätserklärung und keine CE-Kennzeichnung. Weder Repository-Name, Code, Dokumentation, BLE-Sendungen noch Beispielkonfigurationen behaupten oder suggerieren eine Zertifizierung, Zulassung oder rechtliche Konformität.
>
> Das Projekt dient Entwicklung, Lernen und kontrollierten Tests. Es darf nicht als zertifiziertes, zugelassenes, konformes oder rechtlich ausreichendes Remote-ID-System dargestellt, beworben, gekennzeichnet oder als solches verwendet werden. Dass ein Empfänger OpenDroneID-Daten anzeigt, ist kein Nachweis für Zertifizierung oder Konformität des Senders. Vor jeder realen Nutzung müssen die geltenden luftfahrtrechtlichen, funkrechtlichen und produktsicherheitsrechtlichen Anforderungen eigenständig geprüft werden. Eine Garantie, dass die Implementierung EU-UAS- oder Produktanforderungen erfüllt, wird ausdrücklich nicht gegeben.

Zwei getrennte ESP32-C3-Prototypen zur experimentellen Erprobung von Direct Remote ID:

- **FC/MAVLink**: GPS-Daten vom Betaflight-Flight-Controller.
- **M10 Standalone**: GPS-Daten direkt von einem u-blox-M10-Empfänger.

## Projektstatus und klare Abgrenzung

- Ausschließlich experimenteller Prototyp; keine zertifizierte oder zugelassene Lösung.
- Keine EU-Konformitätsbewertung, keine EU-Konformitätserklärung und keine CE-Kennzeichnung für dieses Projekt.
- Keine Behauptung, dass die Firmware die Delegierte Verordnung (EU) 2019/945, die Durchführungsverordnung (EU) 2019/947 oder andere Vorschriften vollständig erfüllt.
- Ein technisch dekodierbares OpenDroneID-BLE-Signal ist kein Nachweis für Zertifizierung oder Konformität.
- Firmware und Dokumentation sind kein Nachweis einer Zulassung oder Konformität.
- Vor einem realen Einsatz sind Hardware, Funkparameter, Protokollfelder und rechtliche Anforderungen unabhängig zu prüfen.

## Repository-Struktur

```
firmware/
  fc-mavlink/
    remoteid_fc_mavlink.ino
    README.md
  m10-standalone/
    remoteid_m10_standalone.ino
    README.md
docs/
  hardware-and-wiring.md
  protocol-and-limitations.md
README.md
```

## Firmware-Varianten

### FC / MAVLink
[Sketch und Hinweise](firmware/fc-mavlink/README.md)

### M10 Standalone
[Sketch und Hinweise](firmware/m10-standalone/README.md)

## Dokumentation

- [Hardware und Anschluss](docs/hardware-and-wiring.md)
- [Protokollstand und bekannte Grenzen](docs/protocol-and-limitations.md)

## Betreiber- und Gerätekennungen

Die Felder für Betreiber-ID und interne Gerätekennung bleiben in den Sketches absichtlich leer. Keine persönlichen Registrierungsdaten in ein öffentliches Repository committen. Eine intern vergebene Kennung ist nicht automatisch eine ANSI/CTA-2063-A-Seriennummer.

## Umfang der übertragenen Daten

Der vorgesehene Funkumfang beschränkt sich auf OpenDroneID-Nachrichten. Es sollen keine zusätzlichen herstellerspezifischen BLE-Daten wie Flugmodus, Akkustand, Satellitenzahl oder GPS-Qualitätswerte übertragen werden. Die Kennungsfelder bleiben bis zur bewussten Konfiguration leer.

## Funkreichweite und Smartphone-Kompatibilität

Der aktuelle Stand verwendet BLE-Advertising. Die tatsächliche Reichweite hängt unter anderem von Antenne, Einbaulage, Sendeleistung, Empfänger und Umgebung ab; es wird keine bestimmte Reichweite zugesichert.

Als geplante, noch nicht implementierte Erweiterung ist ein Dual-Broadcast vorgesehen:
- bisheriges BLE-Legacy-Advertising als möglichst breit kompatibler Empfangsweg für Smartphones;
- zusätzliches BLE-Extended-Advertising mit Coded PHY (S=8), sofern Controller, Build-Konfiguration, NimBLE-Version und Empfänger dies unterstützen.

**Diese Langstrecken-Erweiterung ist in der aktuellen Firmware auf `main` noch nicht umgesetzt oder getestet.** Coded PHY ist nicht mit jedem Smartphone bzw. jeder Scan-App empfangbar. Die parallele Ausstrahlung und die reale Reichweite müssen erst gebaut, auf Hardware geprüft und mit verschiedenen Smartphones getestet werden. Eine externe 2,4-GHz-Antenne erfordert ein dafür vorgesehenes ESP32-C3-Modul bzw. HF-Layout und eine Prüfung der zulässigen Funkleistung einschließlich Antennengewinn.

## Build- und Teststatus

Ein erfolgreicher Build beider Firmware-Varianten sowie eine unabhängige Prüfung der ausgesendeten OpenDroneID-Nachrichten und der Funkreichweite sind für den Stand auf `main` nicht als bestanden dokumentiert. Geplante Funktionen dürfen nicht als bereits implementiert oder getestet verstanden werden.
