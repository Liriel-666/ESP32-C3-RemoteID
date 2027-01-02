# Arduino IDE: Installation, Kompilieren und Übertragen

Diese Anleitung beschreibt den normalen Weg mit der **Arduino IDE**. ESP-IDF, CMake oder ein eigener ESP32-Core sind dafür nicht erforderlich.

> **Status:** Experimenteller Prototyp, nicht zertifiziert. Die Firmware ist kein Nachweis einer EU-Konformität oder Zulassung.

## 1. Benötigte Software

1. **Arduino IDE 2.x** installieren: https://www.arduino.cc/en/software
2. In der Arduino IDE **Datei → Voreinstellungen** öffnen.
3. Unter „Zusätzliche Boardverwalter-URLs“ diese Adresse eintragen:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
4. **Werkzeuge → Board → Boardverwalter** öffnen.
5. Nach **esp32** suchen und **esp32 by Espressif Systems** installieren.
6. **Sketch → Bibliothek einbinden → Bibliotheken verwalten** öffnen und installieren:
   - **NimBLE-Arduino** von h2zero (2.x)
   - zusätzlich nur für die M10-Variante: **TinyGPSPlus** von Mikal Hart

Die FC/MAVLink-Variante benötigt TinyGPSPlus nicht.

## 2. ESP32-C3 in der Arduino IDE einstellen

ESP32-C3 per USB anschließen und einstellen:

- **Board:** ESP32C3 Dev Module
- **USB CDC On Boot:** Enabled
- **Partition Scheme:** Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)
- **Port:** den COM-Port (Windows) bzw. `/dev/...` (Linux/macOS) des ESP32-C3 auswählen

Wenn dein Board einen separaten USB-UART-Adapter verwendet, kann der Port anders heißen. Bei Problemen den richtigen Port im Geräte-Manager bzw. in der Systemübersicht prüfen.

### Warum diese Partitionierung?

Das Standardprofil weist der App nur etwa 1,25 MiB zu. Mit 4 MB Flash ist das unnötig knapp. **Minimal SPIFFS** reserviert zwei App-Slots mit jeweils 1.966.080 Byte (OTA-fähig) und nur einen kleinen SPIFFS-Bereich. Die Konfigurationsdaten werden weiterhin in NVS gespeichert; SPIFFS wird vom Sketch nicht verwendet. Die Firmware-Datei selbst wird dadurch nicht kleiner, aber sie hat mehr Platz zum Wachsen. Für beide Varianten muss dieses Schema in der Arduino IDE ausgewählt werden; der GitHub-Build verwendet dieselbe Einstellung.

## 3. Sketch für Arduino IDE vorbereiten

Die Arduino IDE erwartet, dass der Sketch-Ordner genauso heißt wie die Haupt- `.ino`-Datei. Lege daher für die jeweilige Variante einen eigenen Ordner an und kopiere die passende Datei hinein.

**FC/MAVLink:**

```
remoteid_fc_mavlink/
└── remoteid_fc_mavlink.ino
```

Quelle im Repository: `firmware/fc-mavlink/remoteid_fc_mavlink.ino`

**M10 Standalone:**

```
remoteid_m10_standalone/
└── remoteid_m10_standalone.ino
```

Quelle im Repository: `firmware/m10-standalone/remoteid_m10_standalone.ino`

Die beiden Varianten sind getrennte Programme. Nicht beide Sketches in denselben Ordner legen.

## 4. Kompilieren und auf den ESP32-C3 übertragen

1. Den gewünschten Sketch-Ordner öffnen.
2. Unter **Werkzeuge → Board** nochmals **ESP32C3 Dev Module** auswählen.
3. Unter **Werkzeuge → Port** den ESP32-C3 auswählen.
4. Auf **Überprüfen** (Häkchen) klicken. Damit wird der Sketch zunächst nur kompiliert.
5. Wenn keine Fehler erscheinen, auf **Hochladen** (Pfeil) klicken.
6. Warten, bis die IDE „Done uploading“ meldet.
7. Falls der Upload nicht startet: BOOT-Taste gedrückt halten, kurz RESET drücken, BOOT loslassen und erneut hochladen. Das ist bei manchen ESP32-C3-Boards nötig.

Der Upload überschreibt die bisherige Firmware auf dem ESP32-C3. Für die andere Hardwarevariante den anderen Sketch kompilieren und hochladen.

## 5. Verkabelung

### FC/MAVLink-Version

| Flight Controller | ESP32-C3 |
|---|---|
| TX1 | GPIO20 (RX) |
| GND | GND |

- UART-Geschwindigkeit: **57600 Baud**.
- Der Flight Controller muss MAVLink 2 mit `GPS_RAW_INT` auf diesem UART ausgeben.
- ESP32-C3 TX wird nicht angeschlossen.
- Ohne gültige/frische GPS-Daten und gültigen ellipsoidischen Höhenwert wird keine Location-Nachricht ausgesendet.

### M10-Standalone-Version

| u-blox M10 | ESP32-C3 |
|---|---|
| TX | GPIO20 (RX) |
| RX | GPIO21 (TX), optional |
| GND | GND |

- UART-Geschwindigkeit im Sketch: **9600 Baud**. Prüfe, ob dein M10-Modul tatsächlich so eingestellt ist.
- GPIO21 ist vorbereitet, sendet aktuell aber keine Konfigurationsbefehle.
- Keine Versorgungsspannung anhand der Modulbezeichnung erraten; Versorgung und Logikpegel des konkreten GPS-Boards prüfen.

## 6. WLAN-Konfiguration

Beim Start öffnet der ESP32-C3 einen passwortgeschützten Konfigurations-Hotspot. Die SSIDs sind `Remote ID EU ESP32 FC` (FC-Version) und `Remote ID EU ESP32 M10` (M10-Version). Mit dem Smartphone verbinden und im Browser **http://192.168.0.1** öffnen.

- Das Standardpasswort lautet **Remote ID** (9 Zeichen).
- Das Passwort kann im Webmenü unter **WLAN-Passwort** geändert werden. Ein leeres Feld lässt das bisherige Passwort unverändert.
- Ein neu gespeichertes Passwort wird im ESP32-NVS gespeichert und beim nächsten Hotspot-Start aktiv.
- FC- und M10-Gerät speichern ihre Passwörter unabhängig voneinander.
- Ohne verbundenes WLAN-Gerät schaltet sich der Hotspot nach drei Minuten ab.
- Sobald mindestens ein Gerät verbunden ist, bleibt der Hotspot aktiv. Wird das letzte Gerät getrennt, wird der Hotspot sofort abgeschaltet.
- Bei beiden Übergängen startet automatisch die WLAN-Remote-ID-Aussendung als Wi-Fi Beacon; Bluetooth LE läuft durchgehend weiter.

Nach Ende des Konfigurationsfensters wird der Hotspot abgeschaltet und WLAN wechselt in den Remote-ID-Sendebetrieb. Es wird kein Router und kein Internet benötigt. Der ESP32-C3 sendet standardisierte 802.11-Beacon-Frames mit einem OpenDroneID Message Pack (ASD-STAN OUI `FA:0B:BC`, Typ `0x0D`, Pack-Kopf `0xF2`). Die Beacons enthalten die jeweils verfügbaren 25-Byte-Nachrichten (Basic ID, Location, System, Operator ID) aus denselben Datenfunktionen wie BLE. Leere IDs bzw. ungültige GPS-Daten werden nach denselben Regeln ausgelassen.

Die aktuelle Implementierung sendet auf 2,4 GHz, WLAN-Kanal 6, mit 100 TU Beacon-Intervall (102,4 ms); der Message-Pack-Inhalt wird mindestens einmal pro Sekunde aktualisiert. WLAN und BLE teilen sich die Funkhardware des ESP32-C3 und werden zeitlich koordiniert. Auswirkungen auf BLE-Intervalle, Paketverluste, Stromverbrauch und tatsächliche Empfangsreichweite müssen noch mit Hardware und einem unabhängigen Wi-Fi-Remote-ID-Empfänger geprüft werden.

## 7. Wichtige Hinweise zum Betrieb

- Beide Sketches verwenden **BLE Legacy Advertising auf 1M PHY**.
- Nach dem Konfigurationsfenster senden beide zusätzlich **OpenDroneID Wi-Fi Beacon Frames** mit einem Message Pack nach ASTM F3411 (OUI `FA:0B:BC`, Typ `0x0D`).
- Diese Arduino-Version aktiviert **kein BLE Extended Advertising / Coded PHY und kein Wi-Fi NAN**.
- Die Betreiber-ID und die interne Gerätekennung bleiben absichtlich leer. Deshalb werden Basic ID und Operator ID nicht als gültige Kennungsnachrichten ausgesendet.
- Beim M10-Sketch müssen Position, Höhe, eine gültige GGA-Fixqualität, Satellitenzahl und Geoidseparation aktuell und gültig sein. Leere oder nicht numerische Geoidwerte werden verworfen. Geschwindigkeit und Kurs sind optional; wenn sie fehlen oder veraltet sind, werden sie als unbekannt codiert. Datum/Zeit ist ebenfalls optional: Ohne gültige UTC-Zeit wird der Zeitstempel als unbekannt übertragen.
- Ein erfolgreiches Hochladen bedeutet nur, dass die Firmware auf dem ESP32 gespeichert wurde. Es bestätigt weder die korrekte Funkübertragung noch eine Zertifizierung oder rechtliche Konformität.

## 8. Signierte OTA-Updates

Die Firmware enthält einen signierten Updatepfad auf Basis der Signaturprüfung des Arduino-ESP32-Update-Systems. Verwendet wird RSA-PSS mit SHA-256. An die App-Binärdatei wird eine feste 512-Byte-Signaturzone angehängt. FC/MAVLink und M10 Standalone besitzen **unterschiedliche öffentliche Prüfschlüssel**; ein mit dem jeweils anderen privaten Schlüssel signiertes Image darf nicht akzeptiert werden.

### Schlüsselstatus

Die echten öffentlichen Schlüssel sind bereits in die Firmware-Header eingebettet:
- FC/MAVLink: `firmware/fc-mavlink/ota_public_key.h`
- M10 Standalone: `firmware/m10-standalone/ota_public_key.h`

Die dazugehörigen privaten Schlüssel bleiben lokal auf dem Rechner und dürfen niemals in GitHub, Dropbox-Freigaben oder Releases hochgeladen werden. Die Schlüsselpaare wurden mit dem lokalen Werkzeug erzeugt; **keine neuen Schlüssel erzeugen und vorhandene Schlüssel nicht überschreiben**. Sichere die beiden privaten PEM-Dateien und ihre Passphrase getrennt und zuverlässig.

### Wann ist OTA aktiv?

Der OTA-Endpunkt wird nur eingebaut, wenn der Sketch mit beiden Build-Flags kompiliert wird:
- `-DUPDATE_SIGN`
- `-DREMOTEID_OTA_PUBLIC_KEY_READY=1`

Ein normaler Kompiliervorgang direkt in der Arduino IDE setzt diese Flags nicht. In einem solchen normalen Arduino-IDE-Build bleibt OTA deaktiviert; USB-Upload bleibt davon unberührt. Das lokale Update-Werkzeug setzt die Flags beim signierten Build automatisch.

Der GitHub-Actions-Lauf [#117](https://github.com/Liriel-666/ESP32-C3-RemoteID/actions/runs/52848208026) hat beide Varianten mit den jeweiligen Public-Key-Headern und diesen Flags erfolgreich kompiliert. Das ist ein erfolgreicher Compile-Test, aber noch kein Hardwaretest und keine Bestätigung, dass ein signiertes Image bereits auf einem ESP32 installiert oder per OTA übertragen wurde.

### Lokales Update-Werkzeug

Voraussetzungen auf dem PC:
- Python 3.10 oder neuer
- Arduino CLI sowie das ESP32-Boardpaket von Espressif
- NimBLE-Arduino 2.x; zusätzlich TinyGPSPlus für M10
- Python-Paket: `python -m pip install cryptography`

Das vollständige Repository muss lokal vorhanden sein. Das Werkzeug muss im Repository unter `tools/remoteid_update_tool.py` liegen, damit es den übergeordneten Firmware-Ordner findet. Die privaten PEM-Dateien gehören in den Ordner `tools/keys/` neben dem Werkzeug. Bereits erzeugte Schlüssel dorthin kopieren; nicht erneut erzeugen. Der Schlüsselordner ist von Git ausgeschlossen.

Start im Repository-Hauptordner:
```bash
python tools/remoteid_update_tool.py
```

Im Fenster:
1. Die Release-Version eintragen (z. B. `0.1.0`).
2. Für FC/MAVLink **FC / MAVLink bauen und signieren** wählen und die Passphrase des FC-Private-Keys eingeben.
3. Für M10 Standalone **M10 Standalone bauen und signieren** wählen und die Passphrase des M10-Private-Keys eingeben.

Das Werkzeug kompiliert die passende Variante mit aktivierter Signaturprüfung, signiert die App mit dem zugehörigen RSA-2048-Private-Key und legt das Image lokal unter `release/<variante>/<version>/` ab. Die beiden Schlüssel dürfen nicht vertauscht werden. Das Werkzeug lädt keine Dateien automatisch zu GitHub hoch.

### OTA-Upload am Gerät

Bei einem signierten Build wird im Konfigurationsmenü ein Link **Signiertes Firmware-Update** eingeblendet. Nach Verbindung mit dem Konfigurations-Hotspot ist die Uploadseite unter `http://192.168.0.1/update` erreichbar. Dort die zur installierten Variante passende signierte `.bin`-Datei auswählen. Das Gerät prüft die Signatur vor der Aktivierung der neuen App-Partition; ein ungültiges oder unvollständiges Image wird abgelehnt.

**Noch nicht praktisch verifiziert:** Der erste Flash einer Firmware mit aktiviertem OTA-Prüfpfad muss per USB erfolgen. Der konkrete USB-Installationsablauf für das signierte Image sowie der OTA-Transfer und der Negativtest mit einem falschen Schlüssel werden erst mit den ESP32-Modulen geprüft. Bis dahin keine signierten Images als getestete Releases verteilen.

Secure Boot bleibt deaktiviert. Es gibt derzeit keinen Anti-Downgrade-Schutz und keinen automatischen GitHub-Release-Upload. Die Signaturprüfung ersetzt weder Secure Boot noch eine Konformitätsbewertung.

## 9. Häufige Probleme und erste Prüfungen

**„NimBLEDevice.h: No such file or directory“**
- NimBLE-Arduino von h2zero im Bibliotheksverwalter installieren.
- Prüfen, ob die Bibliothek in der IDE unter „Installiert“ erscheint.

**„TinyGPS++.h: No such file or directory“**
- Nur bei der M10-Variante: TinyGPSPlus von Mikal Hart installieren.

**Kein ESP32C3 Dev Module in der Boardliste**
- ESP32-Boardpaket von Espressif Systems im Boardverwalter installieren.
- IDE danach neu starten.

**Kein Port sichtbar / Upload-Verbindungsfehler**
- USB-Datenkabel statt reines Ladekabel verwenden.
- Anderen USB-Port bzw. passenden USB-UART-Treiber prüfen.
- BOOT/RESET-Sequenz wie oben versuchen.

**Hotspot sichtbar, aber die Konfigurationsseite öffnet nicht**
- Mit dem WLAN des ESP32-C3 verbunden bleiben; mobile Daten bzw. automatischen WLAN-Wechsel testweise deaktivieren.
- Adresse exakt als `http://192.168.0.1` (ohne HTTPS) eingeben.
- Prüfen, ob das Smartphone eine IP-Adresse aus dem Netz `192.168.0.x` erhalten hat.

**M10 liefert keinen GPS-Fix**
- GPS-Antenne mit freier Sicht zum Himmel platzieren und dem Empfänger Zeit für einen Fix geben.
- TX des M10 muss mit GPIO20/RX des ESP32-C3 verbunden sein; gemeinsame Masse ist erforderlich.
- Baudrate des M10 prüfen: Der Sketch erwartet 9600 Baud.
- Ohne gültige Position, Fixqualität und Geoidseparation wird keine Location-Nachricht gesendet.

**FC/MAVLink liefert keine GPS-Daten**
- TX des Flight Controllers mit GPIO20/RX verbinden und GND gemeinsam führen.
- UART auf 57600 Baud und MAVLink 2 prüfen.
- Sicherstellen, dass `GPS_RAW_INT` inklusive gültigem ellipsoidischem Höhen-Erweiterungsfeld ausgegeben wird. MSL-Höhe nicht ungeprüft als Ellipsoid-Höhe verwenden.

**Kompilierfehler nach Bibliotheksupdate**
- In der Ausgabe die erste echte `error:`-Zeile suchen; nachfolgende Meldungen sind oft nur Folgefehler.
- ESP32-Boardpaket und NimBLE-Arduino-Version notieren, damit der Fehler reproduzierbar ist.
