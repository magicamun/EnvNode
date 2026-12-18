<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B13 – GPIO 15 aus vier Classic-Profilen entfernt

Die [PCB-Nachweise aus B12](FirmwareArchitectureB12.md) zeigen an Sockelkontakt
23 der vier betroffenen Boards keine Verbindung. Die Korrektur entfernt nur
den allgemeinen GPIO-15-Eintrag aus `provisioning.gpios`. Beide Modulslots,
die technischen Prozessorfähigkeiten und die Plattformfreigaben bleiben gleich.
Beim Mainboard 0.3 fehlen Sockeldaten. Sein Profil bleibt unverändert.

## Auswirkungen auf die Provisionierung

| Profil | GPIO 15 vorher | GPIO 15 nachher | PortMap vorher | PortMap nachher |
| --- | --- | --- | ---: | ---: |
| Mini 0.8 | IOTP | entfällt | 120 B | 117 B |
| Mini 0.9 | IOTP | entfällt | 120 B | 117 B |
| Mini 0.10 | IOTP | entfällt | 120 B | 117 B |
| Flex Duo 0.11 | IOTP | entfällt | 124 B | 121 B |

IOTP steht für Eingang, Ausgang, Interrupt und internen Pull-up. Die vier
geänderten Profile und PortMaps erhalten neue SHA-256-Dateinamen. Beide
Hardwarekataloge und die eingebetteten Tabellen wurden neu erzeugt.
Die alten Dateien bleiben für bereits referenzierte URLs erhalten.
Alle 18 aktuellen Katalog-Hashes wurden geprüft. Das erneute Kodieren der
vier früheren Profile nach Entfernen genau dieses einen Eintrags ergab
jeweils die neuen PortMap-Bytes. Die fünf übrigen Katalogeinträge sind identisch.

**Bestandsgeräte mit alter EEPROM-PortMap** bieten GPIO 15 bis zur erneuten
Provisionierung weiter an. Für die Korrektur das passende aktualisierte Profil
mit derselben Boardrevision und den bisherigen Identitätsdaten verwenden.
Ein Firmwareupdate schreibt die PortMap nicht um. Es gibt keine automatische
Migration und keine revisionsabhängige Ausnahme im Laufzeitcode.

## Verbindliche NC-Prüfung

Der [Profilgenerator](../firmware/scripts/generate_hardware_profiles.py)
weist NC-Konflikte vor dem Schreiben zurück. Die Diagnosematrix bleibt auch
bei widersprüchlichen Angaben verfügbar. Die [Architekturregel und Befehle](UnifiedHardwareProfiles.md)
gelten gleichermaßen für allgemeine GPIOs, I²C, SPI und Modulsteckplätze.

## Speichervergleich

Baseline ist B12 (`b791222`). Werte in Byte für espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Beide Läufe hatten lokale
Protokolldateien und den Build-Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline | B13 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683589 | 1683573 | −16 |
| EnvNode | OTA-Datei | 1690176 | 1690160 | −16 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451549 | −16 |
| Tester | OTA-Datei | 1458160 | 1458144 | −16 |

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) und die
[Profilprüfungen aus B12](FirmwareArchitectureB12.md) liefen vor und nach
der Änderung. Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1`
sind unverändert ausgeklammert. Alle anderen generierten Dateien stimmen mit
dem Worktree überein.

| Prüfung | B12 | B13 |
| --- | ---: | ---: |
| NC-Konflikte | 4 | 0 |
| EnvNode native | 691/691 | 691/691 |
| Tester native | 119/119 | 119/119 |
| Python-Profiltests | 11/11 | 13/13 |
| Browser-Skripte | 6/6 | 6/6 |
| DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Der neue Generator wies bei einer Gegenprobe die unveränderten B12-Daten
mit allen vier Konflikten zurück. Es erfolgten keine Provisionierung,
kein Flashvorgang, keine Hardwareprüfung und kein Release.
