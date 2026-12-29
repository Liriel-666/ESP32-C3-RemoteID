# FC / Betaflight MAVLink

> **EXPERIMENTELL — NICHT ZERTIFIZIERT**
>
> Dieser Sketch ist ausschließlich experimentelle Entwicklungssoftware. Er ist kein zertifiziertes, zugelassenes oder als EU-konform bewertetes Remote-ID-System. Für dieses Projekt liegen keine Konformitätsbewertung, EU-Konformitätserklärung oder CE-Kennzeichnung vor. Weder der Sketch noch seine BLE-Aussendungen dürfen als Nachweis einer Zertifizierung, Zulassung oder rechtlichen Konformität dargestellt oder verwendet werden. Ein empfangbares/dekodierbares OpenDroneID-Signal beweist keine Zertifizierung. Verwendung und Prüfung erfolgen eigenverantwortlich.

Sketch: `remoteid_fc_mavlink.ino`

## Funktion und Anschluss

- ESP32-C3 empfängt MAVLink von Betaflight.
- UART: 57600 Baud.
- Verdrahtung: FC TX1 -> ESP32-C3 GPIO20 (RX), gemeinsame Masse.
- ESP32-TX ist nicht verbunden.
- Erwartete Nutzdaten: MAVLink-2 `GPS_RAW_INT`.
- Für die geodätische Höhe wird das Erweiterungsfeld `alt_ellipsoid` benötigt. Ohne dieses Feld wird keine Location-Nachricht ausgesendet; ein pauschaler Geoid-Offset wird nicht verwendet.
- Zeitquelle: `GPS_RAW_INT.time_usec`; akzeptiert werden nur plausible Unix-UTC-Werte aus 2020–2099. Zeit seit Boot wird nicht als UTC interpretiert.
- Location-Nachrichten werden erst nach Setzen des Startpunkts und nur mit frischem GNSS-Fix, gültiger geodätischer Höhe sowie gültiger Geschwindigkeit und Kurs ausgesendet.

## BLE

Zwei Advertising-Sets senden dieselbe OpenDroneID-Nachricht:
- Set 0: Legacy Advertising auf 1M PHY.
- Set 1: Extended Advertising auf Coded PHY.

Beide Sets sind nicht verbindbar und nicht scannbar. Die Extended-Advertising-Funktion und mindestens zwei Advertising-Sets sind in `sdkconfig.defaults` aktiviert. Die Firmware wählt Coded PHY, bietet über die verwendete öffentliche NimBLE-API jedoch keine separate Einstellung oder Rückmeldung zur S=8-Codierung. Empfang und tatsächliche Codierung müssen daher mit geeigneter Hardware geprüft werden.

## Build

Voraussetzungen: ESP-IDF 5.5.2; der Component Manager lädt Arduino-ESP32 3.3.7 und esp-nimble-cpp 2.6.0 anhand von `main/idf_component.yml`.

```sh
cd firmware/fc-mavlink
idf.py set-target esp32c3
idf.py build
idf.py -p PORT flash monitor
```

Die bisherige Bibliothek NimBLE-Arduino wird für diesen ESP-IDF-Build nicht verwendet. Stattdessen wird `h2zero/esp-nimble-cpp` als ESP-IDF-Komponente eingebunden.

Konfiguration und Telemetrieausgabe müssen zur verwendeten Betaflight-Version und zum UART passen. Insbesondere muss geprüft werden, ob der konkrete Betaflight-MAVLink-Ausgang das MAVLink-2-Erweiterungsfeld `alt_ellipsoid` tatsächlich liefert.

Der Sketch ist ein Prototyp. Build, Parser, GNSS-Datenalter, Höhenbezug, Zeitbasis, beide BLE-Advertising-Sets und jedes OpenDroneID-Feld müssen vor Nutzung getestet werden. Es wird keine Aussage über Zertifizierung oder EU-Konformität getroffen.
