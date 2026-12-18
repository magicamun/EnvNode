<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B9 – Digitale GPIO-Fähigkeiten auf ESP32 Classic

Ausgangspunkt ist der B8-Commit `0915e82`. Die PortMap beschreibt die Anschlüsse
und ihre vorgesehenen Funktionen. Beim Einlesen prüft die Firmware zusätzlich,
ob sie die angegebene Belegung unterstützt.

- [GpioCapabilities.h](../firmware/lib/EnvNodePlatform/include/GpioCapabilities.h)
  verwendet auf dem ESP32 die SDK-Masken `SOC_GPIO_VALID_GPIO_MASK` und
  `SOC_GPIO_VALID_OUTPUT_GPIO_MASK`. Beide Funktionen lehnen Werte ab 64 vor
  dem Bitshift ab. Für native Tests bilden zwei Konstanten den Classic nach.
- [BoardProfile.cpp](../firmware/src/BoardProfile.cpp) behält die bisherige
  EnvNode-Freigabeliste in `usablePin` und verknüpft sie mit der jeweiligen
  Prozessorfähigkeit. GPIO 1 und 6 bleiben beispielsweise gesperrt. GPIO 34,
  35, 36 und 39 dürfen nur als Eingang verwendet werden. GPIO 37 und 38
  bleiben vollständig gesperrt.
- Die weitere PortMap-Prüfung berücksichtigt weiterhin Ressourcenkonflikte.
  Beispielsweise sind GPIO 21 und 22 für den Identitätsbus vorgesehen und
  können nicht zugleich als separate GPIO-Anschlüsse eingetragen werden.

Die Freigabeliste liegt weiterhin im Code. B9 ändert weder Profil-JSON noch
EEPROM-Format, ADC-Zuordnung, Pull-up-Regeln oder Hardwaretreiber.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Lokale Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline 0915e82 | B9 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683589 | 1683589 | 0 |
| EnvNode | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

Die OTA-Dateien wurden separat gemessen. Der Vergleich erfasst keinen Laufzeit-Heap.

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) wurden vor und
nach B9 ausgeführt. Die beiden neuen Fälle in `test_board_port_map` prüfen
alle 256 Pinwerte in beiden Richtungen auf Plattformebene und über
`boardPortMapRuntimeSupported` mit einer PortMap auf Basis des Mini-Profils.

### Ergänzende einmalige Prüfungen

- Ein Hosttest mit UndefinedBehaviorSanitizer erfasste vor B9 alle 512
  Entscheidungen der aus dem Quelltext übernommenen Funktion `usablePin`.
  Der Vergleich nach dem Umbau war bytegleich. Vor weiteren Prüfungen der
  PortMap sind 24 Eingänge und 20 Ausgänge zulässig.
- Der Xtensa-Compiler verglich sowohl die Geräte- als auch die nativen
  Masken mit dem Classic-SDK. Für Pinwerte unter 64 wurden die SDK-Makros
  verwendet, für 64 bis 255 wurde die Ablehnung geprüft, ohne die SDK-Makros
  mit unzulässigen Shiftweiten aufzurufen. Zusätzlich stimmten für beide
  Varianten alle 512 Freigabeentscheidungen mit der Baseline überein.

### Ergebnisse

| Prüfung | Baseline | B9 |
| --- | ---: | ---: |
| EnvNode native einschließlich aller generierten PortMaps | 688/688 | 690/690 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Es gab keine elektrische Prüfung auf Hardware, keinen Flashvorgang und kein Release.
