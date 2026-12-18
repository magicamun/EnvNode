<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B5 – Brownout-Erkennung auf ESP32 Classic

Ausgangspunkt ist der B4-Commit `a4b02ea`. Die neue Funktion
[`wasBrownoutReset()`](../firmware/lib/EnvNodePlatform/include/ResetReason.h)
prüft, ob die ESP-IDF-Reset-Ursache `ESP_RST_BROWNOUT` ist. Sie speichert
keinen Zustand. [EnvNodeFirmware.cpp](../firmware/src/EnvNodeFirmware.cpp)
behält die Entscheidung über die automatische Sondenversorgung.

Beim Start nach einem Brownout bleibt die Warnung
`Automatic probe supply inhibited after brownout` erhalten. Beim ersten
Durchlauf im Normalbetrieb ermittelt die Firmware die Freigabe einmalig.
Nach einem Brownout bleibt die automatische Versorgung für diesen Start
gesperrt. Andernfalls übergibt die Schleife die konfigurierten Sensorplätze
nur, wenn OTA weder aktiv ist noch eine Firmware zum Neustart bereitliegt.
Bei jeder Sperre erhält `updateContinuousSupply` weiterhin `nullptr`.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Lokale Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline a4b02ea | B5 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683569 | 1683569 | 0 |
| EnvNode | OTA-Datei | 1690160 | 1690160 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

Die OTA-Dateien wurden separat gemessen. Die Größen erlauben keine Aussage
über Binäridentität oder Laufzeit-Heap.

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) wurden vor und
nach B5 ausgeführt. Zwei neue Fälle in `test_system_info` verwenden einen
nativen ESP-IDF-Testersatz. Sie prüfen Brownout sowie Einschalten,
Software-Neustart, Watchdog und unbekannte Reset-Ursache.

Ein zusätzlicher einmaliger C++11-Hosttest führte die aus dem Firmwarecode
extrahierten Warn- und Freigabeabschnitte vor und nach B5 aus. Für Brownout,
Einschalten, Software-Neustart und Watchdog prüfte er jeweils alle vier
Kombinationen von `busy()` und `firmwareStaged()`. Er kontrollierte außerdem
den Warntext und genau zwei Abfragen der Reset-Ursache pro simuliertem Start
(eine beim Setup, eine über vier Schleifendurchläufe).

| Prüfung | Baseline | B5 |
| --- | ---: | ---: |
| EnvNode native einschließlich Boost und OTA | 680/680 | 682/682 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Reset- und OTA-Kombinationen | 16/16 | 16/16 |
| Classic-Builds | 2/2 | 2/2 |

Brownout und Sondenversorgung wurden nur simuliert. Es gab keinen
Flashvorgang und kein Release.
