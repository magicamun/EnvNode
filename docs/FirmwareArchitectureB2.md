<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B2 – Systeminformationen auf ESP32 Classic

Die Baseline ist der B1-Commit `b441073`. Der neue Header
[SystemInfo.h](../firmware/lib/EnvNodePlatform/include/SystemInfo.h) kapselt
die Arduino-Zugriffe auf Chipmodell, CPU-Takt in MHz und Flash-Kapazität in Byte.
Die drei Inline-Funktionen fragen die Werte beim Aufruf ab.

Der Quelltextvergleich mit B1 ergab in `Application.cpp` und `WebService.cpp`
ausschließlich die beiden Includes und sieben ersetzte Aufrufe. Startprotokoll
und Webübersicht teilen die Flash-Kapazität weiterhin durch 1024 und zeigen KB
an. Die Webdetailansicht verwendet Byte. Heap-Abfragen bleiben unverändert.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Lokale Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline | B2 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683569 | 1683569 | 0 |
| EnvNode | OTA-Datei | 1690160 | 1690160 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

PlatformIO rechnet mit 327680 Byte RAM und 1835008 Byte je Anwendungsslot.
Die OTA-Dateien wurden separat gemessen. Die Messung erlaubt keine Aussage
über Binäridentität oder Laufzeit-Heap.

## Regressionstests

Die [Befehle aus B1](FirmwareArchitectureB1.md) wurden vor und nach dem Umbau
ausgeführt. Die neue Suite `test_system_info` prüft das Modell `ESP32-test`,
160 MHz und 8388608 Byte mit dem nativen Arduino-Mock.

| Prüfung | Baseline | B2 |
| --- | ---: | ---: |
| EnvNode native | 674/674 | 677/677 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 68/68 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Die Anzeige wurde im Quelltext verglichen. Es gab keinen Gerätetest,
keinen Flashvorgang und kein Release.
