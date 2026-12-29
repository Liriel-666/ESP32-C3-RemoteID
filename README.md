# ESP32-C3 Remote ID

> **EXPERIMENTAL PROJECT — NOT CERTIFIED**
>
> This repository contains experimental development firmware and hardware concepts only. It is **not an EU-certified or otherwise certified Remote ID product**, has not undergone a conformity assessment, and is not supplied with an EU declaration of conformity or CE marking. Nothing in this repository, its names, code, documentation, BLE broadcasts, or example configurations claims or implies certification, approval, or legal conformity.
>
> The project is for development, learning, and controlled testing. It must not be presented, advertised, labelled, or relied upon as a certified, approved, compliant, or legally sufficient Remote ID system. A receiver displaying OpenDroneID data does not establish that the transmitting device is certified or compliant. Users are responsible for checking applicable aviation, radio, and product requirements before any real-world use. No guarantee is made that the implementation satisfies EU UAS or product requirements.

Zwei getrennte ESP32-C3-Prototypen zur experimentellen Erprobung von Direct Remote ID:

- **FC/MAVLink**: GPS-Daten vom Betaflight-Flight-Controller.
- **M10 Standalone**: GPS-Daten direkt von einem u-blox-M10-Empfänger.

## Projektstatus und klare Abgrenzung

- Ausschließlich experimenteller Prototyp; keine zertifizierte oder zugelassene Lösung.
- Keine EU-Konformitätsbewertung, keine EU-Konformitätserklärung und keine CE-Kennzeichnung für dieses Projekt.
- Keine Behauptung, dass die Firmware die Delegierte Verordnung (EU) 2019/945, die Durchführungsverordnung (EU) 2019/947 oder andere Vorschriften vollständig erfüllt.
- Ein technisch dekodierbares OpenDroneID-BLE-Signal ist kein Nachweis für Zertifizierung oder Konformität.
- Die Firmware und die Dokumentation dürfen nicht als Nachweis einer Zulassung oder Konformität verwendet werden.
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
Es werden keine zusätzlichen herstellerspezifischen BLE-Daten wie Flugmodus, Akkustand, Satellitenzahl oder GPS-Qualitätswerte übertragen. Der Funkumfang beschränkt sich auf OpenDroneID-Nachrichten. Die Kennungsfelder bleiben bis zur bewussten Konfiguration leer.

## Build-Status
Ein erfolgreicher Arduino-/ESP32-Build und eine Prüfung der ausgesendeten OpenDroneID-Nachrichten sind noch nicht dokumentiert.
