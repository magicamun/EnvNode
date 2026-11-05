# AnalogHydroPressure Rev. 0.6: Diagnosebasis

EnvNode-owned content: see ../../LICENSE
(LicenseRef-EnvNode-Use-and-Redistribution-1.0).

Stand 2026-11-05: `feature/analog-hydro-pressure` wurde mit lokalem `main`
`c20fdf3` (Firmware 0.8.7) zusammengeführt, Merge `7c6d981`.
Vorher: 1 eigener Commit, 130 fehlende main-Commits.
Lokale Hardwareänderungen bleiben uncommitted; Sicherung im Git-Stash
`2339f915502840b24e7ee7ccdc360b79d7f68cf4`.

## Diagnose vorbereiten

Aus `firmware/`: `pio run -e esp32dev_serial_diagnostics`.
Das zusätzliche Build-Flag aktiviert SerialLogger-Schreibdiagnose; es aktiviert
keine gespeicherten UDP-Einstellungen und keinen ADS1115-Treiber.
Serielle Baudrate: 115200. Upload/Monitor-Port vor Verwendung kontrollieren;
`platformio.local.ini` enthält noch `/dev/cu.usbserial-3`, beim Abgleich war
stattdessen `/dev/cu.usbserial-0001` vorhanden. Keine Zuordnung zum Testgerät
oder Verbindung wurde vorgenommen.

Auf dem Gerät unter `/network-logging` Zieladresse/UDP-Port kontrollieren,
Netzwerkprotokollierung, Systemprotokolle und erweiterte Systemdiagnose
aktivieren. Empfang mit Testnachricht und tatsächlichem Empfängerprotokoll
prüfen. Keine fremde Zieladresse oder Gerätekonfiguration wurde übernommen.
Details: [Diagnoseaufzeichnung](../DiagnosticRecording.md).

## Erste Hardwareprüfung

Stromlos J1/J2 synchron auf den gewünschten Bus setzen; J6 mit genau einer
Adresskappe bestücken. Zunächst ohne Sonde und mit Boost deaktiviert prüfen.
Unter `/diagnostics` I2C-Scan auslösen: EEPROM auf I2C0 (Slot A 0x52,
Slot B 0x53), ADS1115 auf gewähltem Bus/Adresse 0x48 bis 0x4B.
Ein I2C-ACK bestätigt die Erreichbarkeit, nicht die Messgenauigkeit.

Die Firmware hat weiterhin keinen registrierten ADS1115-Drucksensorpfad.
Bus-/Adressprüfung und Identifikation sind möglich; ADS-Rohmessungen und
gezielter Boost-Betrieb benötigen weitere Integration. Keine Firmware wurde
aufgespielt und kein Boost eingeschaltet.

## Validierung des Abgleichs

- `esp32dev_serial_diagnostics`: erfolgreich gebaut, Firmware 0.8.7.
- RAM statisch 100912/327680 Bytes, Flash 1574401/1835008 Bytes.
- `test_board_provisioning`, `test_i2c_transport`, `test_udp_logging`:
  23/23 Tests bestanden (einschließlich UDP-Loopback).
- Image: `firmware/.pio/build/esp32dev_serial_diagnostics/envnode-0.8.7.bin`.
- Hardwareänderungen: neun vorher geänderte Dateien bytegenau gegen Stash
  kontrolliert; keine offenen Mergekonflikte, `git diff --check` erfolgreich.
- Diese Prüfungen bestätigen Build und Softwaretests, keine physische Messung.

## Erste ADC-Integration (2026-11-05)

Hardware-Prüfnachweis des Nutzers: Slot A, EEPROM 0x52. ADS1115 auf beiden
Bussen und allen vier Adressen erreichbar (acht Kombinationen geprüft).
Aktuelle Jumperstellung: I2C1 / 0x49. U3-Pin-1-Markierung gefunden und
korrekte Orientierung vom Nutzer bestätigt. Die Boost-Stufe ist unvollständig.

Die neue Teststufe liefert AIN0 gegen GND als `input_voltage` in Volt.
Keine Druckkalibrierung, Stromschleifenspeisung oder automatische Boosterkennung.
Der 150-Ohm-Shunt ergibt nominal 0,6/1,8/3,0 V bei 4/12/20 mA; daraus wird
in dieser Stufe noch kein Druck abgeleitet.

### Vorgehen nach Build und Flash

1. Unter Hardware/Provisioning das lokale Profil **EnvNode AnalogHydroPressure
   0.6**, Modul-Slot **A**, auswählen. Aktuellen EEPROM-Inhalt lesen, prüfen,
   Schreibbestätigung setzen und provisionieren. Mainboard-EEPROM unverändert lassen.
2. Das Profil identifiziert Rev.0.6 und reserviert AUX_GPIO2. Der ADC erscheint
   im Modulinventar als `SensorConfigurationRequired`: ein Sensor-Slot ist
   manuell zu konfigurieren. Kein fest verdrahteter ADC-Bus und keine feste
   ADC-Adresse werden vom Moduldeskriptor reserviert.
3. Sensor-Slot aktivieren: **ADS1115 AIN0**, Bus **I2C1**, Adresse **0x49**,
   Intervall zunächst **1000 ms**. Speichern und Sensoränderungen anwenden.
   Andere Bus-/Adresswerte sind auf I2C0/I2C1 und 0x48–0x4B beschränkt und
   müssen zur physischen Jumperstellung passen. Änderungen erfolgen stromlos.
4. Unter Messwerten Eingangsspannung beobachten. Ohne Sonde ist ungefähr 0 V
   plausibel, wenige negative Codes in der Nähe von Null werden nicht verborgen.
5. Für Rohdaten Netzwerkprotokollierung und **erweiterte Diagnose dieses
   Sensor-Slots** aktivieren. UDP-Ereignis `ads1115_sample`: `bus`, `address`
   (dezimal), vorzeichenbehafteter `raw`, gelesener `config`, bei Erfolg
   `voltage_v`, und `fault`. `none` bedeutet gültig. NACK, kurze Reads,
   Konfigurationsabweichung, 100-ms-Timeout und Sättigung liefern ungültige
   Messungen und Diagnose; nachfolgende Messversuche können wieder erfolgreich sein.

Der Treiber nutzt Einzelmessung, AIN0/GND, PGA ±4,096 V, 128 SPS,
Komparator aus: Startregister 0xC383, Nutzkonfiguration 0x4383.
Skalierung 125 µV/Code. Registerprüfung und Conversion-Ready erfolgen ohne
Warteschleife im normalen Service-Zyklus. Datenblatt:
https://www.ti.com/lit/ds/symlink/ads1115.pdf (Registerbeschreibung).
Der PGA-Bereich erhöht nicht die zulässige Eingangsspannung über VDD.

### Boost bleibt aus

Das Modulprofil enthält eine explizite, ausschließlich LOW erlaubende
`safe-output`-Bindung für AUX_GPIO2. Die Firmware setzt nach gültiger,
kompatibler Erkennung (Start und Provisioning) zuerst den Ausgangslatch LOW,
dann den Pin auf Ausgang. Es wird kein schaltbarer Boost-Aktor angelegt.
Der ADC-Treiber führt keinerlei GPIO-Zugriffe aus.

Bis zur gültigen Identifikation und während Reset/Boot muss der elektrische
Enable-Pulldown **R5 (100 kOhm)** den Aus-Zustand sicherstellen. In der
Bestückungsliste des Nutzers war R5 noch nicht genannt: vor späterem Aufbau
und Test der vollständigen Boost-Stufe bestücken. Ein LOW an Enable trennt
eine vollständige Boost-Schaltung nicht galvanisch von 5 V. J4 bleibt für
alle ersten Tests frei; keine externe Einspeisung nötig.

Softwarevalidierung der ersten ADC-Integration: 76 native Tests bestanden
(ADC-Routen/Fehlerfälle, NVS/Backup, Messmetadaten, Provisioning-Webrouten,
Moduldeskriptor/-speicherung und LOW-Sicherung). Zwei Node-Formulartests prüfen
Profilwahl/Schreibschutz und ADS1115-/BME280-/SHT-Adresswechsel. Die erzeugten
Hardwareprofile sind konsistent. Physische ADC-Messwerte sind noch vom Nutzer
zu prüfen; die Softwaretests ersetzen keine Hardware-Abnahme.
