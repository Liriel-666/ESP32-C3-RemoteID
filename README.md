# ESP32-C3 Remote ID

Zwei getrennte ESP32-C3-Prototypen zur Erprobung von Direct Remote ID:

- **FC/MAVLink**: GPS-Daten vom Betaflight-Flight-Controller.
- **M10 Standalone**: GPS-Daten direkt von einem u-blox-M10-Empfänger.

> **Wichtiger Hinweis:** Dies ist ein nicht zertifiziertes Entwicklungsprojekt. Die Implementierung ist weder eine bestätigte EU-Konformitätserklärung noch eine Garantie, dass alle Anforderungen aus Delegierter Verordnung (EU) 2019/945 / Durchführungsverordnung (EU) 2019/947 erfüllt werden. Vor einem realen Betrieb sind Protokoll, Funkverhalten und rechtliche Anforderungen unabhängig zu prüfen.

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
