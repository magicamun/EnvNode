<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B10 – GPIO-Belegung der Classic-Hardwareprofile

**Alle neun Profile passen zur bisherigen Freigabe.** Zusammen verwenden sie
21 der 24 erlaubten Pins. GPIO 0, 2 und 12 kommen in keinem Profil vor und
bleiben für bisher unbekannte EEPROM-PortMaps nach den bisherigen Regeln
verfügbar. Aus der Belegung der neun Profile lässt sich daher keine gleichwertige
globale Freigabeliste ableiten.

Der [Profilgenerator](../firmware/scripts/generate_hardware_profiles.py) prüft
bei jeder Generierung die Einträge unter `provisioning`. Er verwendet eine
festgehaltene Classic-Referenz aus B9 (Commit `605d736`). Der Vergleich mit
den aufgezeichneten 512 Entscheidungen von `usablePin` ergab keine Abweichung.
Bei einer späteren Änderung der Plattform oder der Freigabeliste muss diese
Referenz erneut abgeglichen werden. Die Firmware und ihre Laufzeitprüfung
bleiben unverändert.

## Vergleichsmatrix

**Chip** gibt die digitalen Möglichkeiten des Classic laut B9 an. **B9** zeigt
die allgemeine EnvNode-Freigabe vor weiteren Konfliktprüfungen. G1 bis G3
gruppieren Profile mit identischer GPIO-Belegung. Eine Zelle kann mehrere
deklarierte Rollen enthalten. Das bedeutet keine gleichzeitige Nutzung.

| Kürzel | Bedeutung |
| --- | --- |
| I / O | Digitaler Eingang / Ausgang |
| A / T / P | Analogeingang / Interrupt / interner Pull-up |
| A. oder B. | Modulsteckplatz mit AUX1, AUX2 oder Chip-Select (CS) |
| – | Gesperrt in B9 bzw. im jeweiligen Profil unbelegt |

| GPIO | Chip | B9 | G1 | G2 | G3 |
| ---: | --- | --- | --- | --- | --- |
| 0 | IO | IO | – | – | – |
| 1 | IO | – | – | – | – |
| 2 | IO | IO | – | – | – |
| 3 | IO | – | – | – | – |
| 4 | IO | IO | IOTP, A.AUX1 | IOTP | IOTP |
| 5 | IO | IO | A.CS | IOTP, A.CS | IOTP, A.CS |
| 6 | IO | – | – | – | – |
| 7 | IO | – | – | – | – |
| 8 | IO | – | – | – | – |
| 9 | IO | – | – | – | – |
| 10 | IO | – | – | – | – |
| 11 | IO | – | – | – | – |
| 12 | IO | IO | – | – | – |
| 13 | IO | IO | IOTP, A.AUX2 | IOTP, A.AUX2 | IOTP, A.AUX2 |
| 14 | IO | IO | IOTP, B.AUX1 | IOTP | IOTP, B.AUX2 |
| 15 | IO | IO | IOTP | – | IOTP |
| 16 | IO | IO | IOTP, B.AUX2 | IOTP | IOTP |
| 17 | IO | IO | IOTP | IOTP | IOTP |
| 18 | IO | IO | IOTP, SPI.CLOCK | IOTP, SPI.CLOCK | IOTP, SPI.CLOCK |
| 19 | IO | IO | IOTP, SPI.MISO | IOTP, SPI.MISO | IOTP, SPI.MISO |
| 20 | IO | – | – | – | – |
| 21 | IO | IO | I2C0.SDA | I2C0.SDA | I2C0.SDA |
| 22 | IO | IO | I2C0.SCL | I2C0.SCL | I2C0.SCL |
| 23 | IO | IO | IOTP, SPI.MOSI | IOTP, SPI.MOSI | IOTP, SPI.MOSI |
| 25 | IO | IO | I2C1.SDA | I2C1.SDA | I2C1.SDA |
| 26 | IO | IO | I2C1.SCL | I2C1.SCL | I2C1.SCL |
| 27 | IO | IO | B.CS | IOTP | IOTP, B.CS |
| 32 | IO | IO | IOATP | IOATP | IOATP, B.AUX1 |
| 33 | IO | IO | IOATP | IOATP, A.AUX1 | IOATP, A.AUX1 |
| 34 | I | I | A | A | A |
| 35 | I | I | A | A | A |
| 36 | I | I | A | A | A |
| 37 | I | – | – | – | – |
| 38 | I | – | – | – | – |
| 39 | I | I | A | A | A |

- **G1** `mainboard-0.3`
- **G2** `weather-0.2-pcb0.2.1`, `weather-0.3-pcb0.3.0`, `weather-0.4-pcb0.4`, `sense-uno-0.5-pcb0.5`
- **G3** `mini-0.8-pcb0.8.1`, `mini-0.9-pcb0.9.0`, `mini-0.10-pcb0.10.0`, `flex-duo-0.11-pcb0.11.0`

Belegt sind 21 von 24 GPIOs. Unbelegt bleiben 0, 2, 12.

GPIO 24 und 28 bis 31 sind im Classic-SDK ungültig. Auch Werte ab 40 werden
abgewiesen. Die Prüfung verlangt Ausgangsfähigkeit für digitale Ausgänge,
interne Pull-ups, I²C-Leitungen, CS, SPI-Takt und MOSI. Für AUX und MISO
genügt Eingangsfähigkeit. Analogangaben unter GPIO 32 werden wie in B9
abgewiesen. Die Prüfung ersetzt weder die Ressourcenkonfliktprüfung noch die
SCT-Kanalzuordnung. Ein Fehler benennt Profil, Pin und betroffene Rolle.

## Speichervergleich

Alle Werte in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Beide Build-Kennungen enthalten
wegen lokaler Protokolldateien den Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline 605d736 | B10 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683589 | 1683589 | 0 |
| EnvNode | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

## Prüfungen

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) liefen vor
und nach dem Umbau. Die Matrix und die zusätzlichen Tests können im Verzeichnis
`firmware` ohne Neugenerierung der veröffentlichten Dateien ausgeführt werden.

```sh
python3 -B scripts/generate_hardware_profiles.py --gpio-matrix
python3 -B test/tools/test_gpio_profiles.py
```

| Prüfung | Baseline | B10 |
| --- | ---: | ---: |
| EnvNode native | 690/690 | 690/690 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |
| Neue Python-Tests für die GPIO-Prüfung | – | 7/7 |

Alle 89 im Speicher generierten Ausgaben hatten vor und nach B10 dieselben
Dateinamen und SHA-256-Werte. Die neun veröffentlichten Profil-JSONs und
ihre neun EEPROM-PortMaps stimmen bytegenau mit den generierten Daten überein.

**Bekannte Abweichung im Tester-v1-Bestand.** Der globale Generatorlauf mit
`--check` schlägt bereits auf der Baseline fehl. Unter
`docs/site/assets/testboard/v1` fehlen für Sense Uno und Flex Duo jeweils
eine SVG- und eine CBOR-Datei. Außerdem weicht `catalog.cbor` ab. Die fünf
Abweichungen sind unverändert und für B10 ausgeklammert. Der globale Check
behält seine bisherige Funktion. Alle weiteren 84 Ausgaben stimmen mit den
Dateien im Worktree überein.

Kein Flashvorgang, kein Release und keine Messung des Laufzeit-Heaps.
