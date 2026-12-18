<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B14 – Funktionale Gleichheit der Modulslots

Der [Profilgenerator](../firmware/scripts/generate_hardware_profiles.py) prüft
vor der Ausgabe die Slotbelegung jedes Profils. Für einen separaten Prüflauf
ohne Schreibzugriff auf die generierten Dateien genügt aus `firmware/` folgender Befehl.

```sh
python3 -B scripts/generate_hardware_profiles.py --check-module-slots
```

| Profil | A · AUX1 / AUX2 / CS | B · AUX1 / AUX2 / CS | AUX1 mit AnalogInput |
|---|---|---|---|
| Mainboard 0.3 | 4 / 13 / 5 | 14 / 16 / 27 | keiner |
| Mini 0.8, 0.9, 0.10 und Flex Duo 0.11 | 33 / 13 / 5 | 32 / 14 / 27 | A und B |
| Weather 0.2, 0.3, 0.4 und Sense Uno 0.5 | 33 / 13 / 5 | entfällt | A |

Für Slot A gilt die EEPROM-Adresse `0x52`, für B `0x53`. Jeder Slot darf
nur einmal vorkommen. B setzt A voraus. AUX1, AUX2 und CS müssen innerhalb
eines Profils sechs verschiedene Pins belegen, bei einem Slot entsprechend drei.
Die Plattformprüfung verlangt für CS einen Ausgang. Ist CS zusätzlich als
allgemeiner GPIO deklariert, muss er `DigitalOutput` erlauben.

Der Generator vergleicht AUX1 mit AUX1 und AUX2 mit AUX2 als Mengen der
deklarierten Fähigkeiten. Auch `fiveVolt` muss übereinstimmen. Damit bleibt
das Mainboard ohne Sonderregel gültig. PWM ist keine eigene Profilfähigkeit.
Die Prüfung belegt weder elektrische Eigenschaften noch die reale Verdrahtung.

## Regression gegen 63c001a

Die [Python-Tests](../firmware/test/tools/test_gpio_profiles.py) steigen von
13 auf 24 bestandene Tests. Gegenproben decken fehlende und asymmetrische
AUX-Freigaben, Pinüberschneidungen, CS, Versorgung, Kennungen und Adressen ab.
Die Reihenfolge der Slots und der Fähigkeiten darf variieren.

Alle neun Profile bestehen die Slot- und NC-Prüfung. Beide GPIO-Matrizen und
die Prüfsummen aller 89 Generatorausgaben bleiben gleich. Die neun JSON-
und neun PortMap-Dateien stimmen mit den SHA-256-Werten des Hardwarekatalogs
überein. Der globale Dateiabgleich zeigt weiterhin die fünf bekannten
Tester-v1-Abweichungen in `docs/site/assets/testboard/v1` (zwei SVGs, zwei
CBOR-Dateien und der Katalog). Diese Altbestände bleiben unverändert.

Die sechs Browser-Skripte und die DMA-Fehlerinjektion bestehen vor und nach B14.
Beide PlatformIO-Läufe bestehen alle 810 nativen Tests in 69 Suiten
(`native`, `testboard_native`) und beide Builds (`esp32dev`, `testboard`).

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683573 | 1683573 | 0 |
| | OTA-Datei | 1690160 | 1690160 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

B14 ändert weder Firmware noch Profile oder EEPROM-Format. Keine Messung
des Laufzeit-Heaps, keine Provisionierung, kein Flashen und kein Release.
