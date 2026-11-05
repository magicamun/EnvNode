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
