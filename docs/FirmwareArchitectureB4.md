<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B4 – Allgemeine Heap-Abfragen auf ESP32 Classic

[GeneralHeap.h](../firmware/lib/EnvNodePlatform/include/GeneralHeap.h) stellt
`freeHeap()` und `largestHeapBlock()` bereit. Sie delegieren direkt an
`ESP.getFreeHeap()` und `ESP.getMaxAllocHeap()`. Die Abfragen für internen,
byteadressierbaren Speicher aus B1 behalten ihren eigenen Filter.

Der Vergleich mit `f9ce734` ergab ausschließlich neue Includes und ersetzte
Aufrufe in Application (1), WebService (14) und HttpsProfileTransport (2).
Nach Rückübersetzung dieser Änderungen waren die drei Dateien bytegleich mit
der Baseline. Damit bleiben Formatierung, Logtexte und Grenzwerte erhalten.

## Speichervergleich

Alle Angaben in Byte. Die Messungen verwenden espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Lokale Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline f9ce734 | B4 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683553 | 1683569 | +16 |
| EnvNode | OTA-Datei | 1690144 | 1690160 | +16 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

Die frisch gemessene EnvNode-Baseline liegt bei Flash und OTA-Datei jeweils
16 Byte unter den im B3-Protokoll festgehaltenen Werten. Die Differenzen
beziehen sich auf die beiden aktuellen Läufe. Im B4-ELF von EnvNode weist
`xtensa-esp32-elf-nm -SC` beide Wrapper als eigene Funktionen mit jeweils
13 Byte aus. Die Symbolgrößen lassen sich nicht direkt mit der Änderung der
gesamten Firmwaregröße gleichsetzen. Der Laufzeit-Heap wurde nicht gemessen.

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) wurden vor und
nach B4 ausgeführt. Die zwei neuen Fälle in `test_system_info` prüfen getrennt
200000 Byte freien Heap und 100000 Byte als größten Block im Arduino-Mock.

Der HTTPS-Transport ist durch `#ifdef ARDUINO` vom nativen Testlauf ausgenommen.
Ein zusätzlicher C++11-Hosttest prüfte vor und nach B4 die aus dem Quelltext
extrahierte Eingangsbedingung mit gültigem Dateinamen und zulässiger Größe.
Er kombinierte 69999, 70000 und 70001 Byte freien Heap mit 23999, 24000 und
24001 Byte größtem Block. Alle neun Kombinationen verhielten sich in beiden
Läufen wie erwartet. Die Speicherprüfung lässt den Download ab 70000 Byte
freiem Heap und 24000 Byte größtem Block zu. Es fand kein HTTPS-Abruf statt.

| Prüfung | Baseline | B4 |
| --- | ---: | ---: |
| EnvNode native | 678/678 | 680/680 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| HTTPS-Grenzwertkombinationen | 9/9 | 9/9 |
| Classic-Builds | 2/2 | 2/2 |

Es gab keinen Flashvorgang und kein Release.
