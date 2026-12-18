<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B11 – GPIO-Freigaben der Classic-Plattform

Ausgangspunkt ist der B10-Commit `9c5d7b0`. Bei der Laufzeitprüfung einer
EEPROM-PortMap wirken drei Regeln zusammen.

1. [GpioRestrictions.h](../firmware/lib/EnvNodePlatform/include/GpioRestrictions.h)
   enthält die bisherige EnvNode-Classic-Freigabeliste. `isPlatformGpioAllowed`
   akzeptiert 24 Pinwerte unabhängig von der Richtung.
2. [GpioCapabilities.h](../firmware/lib/EnvNodePlatform/include/GpioCapabilities.h)
   prüft die technische Eignung für die gewünschte Richtung anhand der SDK-Masken.
   Zusammen lassen beide Prüfungen 24 Eingänge und 20 Ausgänge zu.
3. [BoardProfile.cpp](../firmware/src/BoardProfile.cpp) prüft in
   `boardPortMapRuntimeSupported` zusätzlich die konkrete Belegung einschließlich
   Identitätsbus und Ressourcenkonflikten. Die Freigabe allein aktiviert keinen Pin.

## Herkunft der Classic-Regeln

Die Freigabeliste ist bereits in `940db7c` bei Einführung der persistenten
PortMaps in `usablePin` enthalten. B11 übernimmt sie unverändert. Die folgende
Zuordnung dokumentiert die vorhandenen Belege und offene Fragen. Aus einem
SDK-Pin-Mapping allein lässt sich die ursprüngliche Entwurfsentscheidung
nicht ableiten.

| GPIO | Bisherige Regel und Beleg |
| --- | --- |
| 0, 2, 12 | Zugelassen, in keinem der neun aktuellen Profile belegt. Die [B10-Matrix](FirmwareArchitectureB10.md) zeigt die Differenz. |
| 1, 3 | Gesperrt. Das Classic-SDK ordnet UART0 TX und RX in `soc/uart_pins.h` diesen Pins zu. Die [Sense-Uno-Testdaten](../firmware/hardware-profiles/sense-uno-0.5-pcb0.5.json) führen beide Netze als unverbunden. |
| 6–11 | Gesperrt. Das Classic-SDK führt die sechs Leitungen unter `SPI_IOMUX_PIN_NUM_*` in `soc/spi_pins.h`. |
| 20, 37, 38 | Im Classic-SDK als Eingänge vorhanden, für EnvNode gesperrt. Ein konkreter historischer Sperrgrund ist in den untersuchten Quellen nicht belegt. |
| 34, 35, 36, 39 | Zugelassen. Die Ausgangsmaske des Classic-SDK schließt sie als Ausgänge aus. |
| 24, 28–31 und ab 40 | Bereits technisch ungültig laut `soc/soc_caps.h`. |

Die Regeln gelten für den untersuchten Classic-Stand. Ihre Übertragbarkeit
auf S3 wurde nicht geprüft. Boardprofile, EEPROM-Format und Treiber blieben
unverändert.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Die lokalen Protokolle im Firmware-
Verzeichnis führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline 9c5d7b0 | B11 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683589 | 1683589 | 0 |
| EnvNode | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

## Prüfungen

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) und die
[Profilprüfungen aus B10](FirmwareArchitectureB10.md) liefen vor und nach
dem Umbau. Der neue native Test in `test_board_port_map` vergleicht alle
256 Pinwerte mit der expliziten B10-Liste.

Ein separater Hosttest mit UndefinedBehaviorSanitizer erfasste vor B11 die
Freigabebedingung und `usablePin` direkt aus dem Quelltext. Nach B11 stimmten
alle 256 Freigaben und alle 512 Richtungskombinationen bytegenau überein.
Eine zusätzliche Xtensa-Kompilierung prüfte dieselben Fälle mit statischen
Zusicherungen und verglich die Prozessorfähigkeiten mit dem Classic-SDK.

Die B10-Matrix und SHA-256-Werte aller 89 Generatorausgaben sind unverändert.
Alle neun Profil-JSONs und neun EEPROM-PortMaps stimmen mit ihren Katalog-Hashes
überein. Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1`
bestehen in beiden Läufen und sind wie in B10 ausgeklammert.

| Prüfung | Baseline | B11 |
| --- | ---: | ---: |
| EnvNode native | 690/690 | 691/691 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Python-Profiltests | 7/7 | 7/7 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Keine elektrische Prüfung auf Hardware, keine Messung des Laufzeit-Heaps,
kein Flashvorgang und kein Release.
