<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B8 – ADC-Kanalzuordnung für SCT013 auf ESP32 Classic

Ausgangspunkt ist der B7-Commit `c6706e3`. Die Tabelle in
[AdcChannelMap.h](../firmware/lib/EnvNodePlatform/include/AdcChannelMap.h)
enthält ausschließlich die vier bisher von beiden SCT-Treibern unterstützten
Classic-Zuordnungen. Sie ist keine vollständige Liste der ADC-Pins des Chips.

| GPIO | ADC-Einheit | Kanal | Index des Timer-Kontexts |
| ---: | ---: | ---: | ---: |
| 34 | 1 | 6 | 0 |
| 35 | 1 | 7 | 1 |
| 36 | 1 | 0 | 2 |
| 39 | 1 | 3 | 3 |

- Die Plattform löst einen GPIO mit `resolveAdcChannel` in Einheit und Kanal
  auf. Für alle anderen GPIOs liefert die Funktion `false`.
- Das Boardprofil entscheidet weiterhin über die Freigabe mit `supportsSctPort`.
  Die Zuordnung allein schaltet keinen Anschluss frei. Boardprofile,
  Hardwareprofil-JSON und die Aufrufer der Freigabe blieben unverändert.
- Beide Treiber akzeptieren nur ADC1. Der DMA-Treiber verwendet die
  Kanalnummer für Maske und Abtastmuster. Der Wert 0 im DMA-Muster bezeichnet
  weiterhin die erste ADC-Einheit. Der Treiber ohne DMA erhält zusätzlich
  den optionalen Tabellenindex für seine vier festen Timer-Kontexte. Die
  Kanalnummer 7 ist beispielsweise dem Kontext 1 zugeordnet.

Kalibrierung, Dämpfung, Abtastraten, Messwertberechnung sowie das Pausieren
und Wiederaufnehmen bei OTA blieben unverändert. B8 enthält kein S3-Ziel.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Lokale Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline c6706e3 | B8 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683585 | 1683589 | +4 |
| EnvNode | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

Die OTA-Dateien wurden separat gemessen. Der Vergleich erfasst keinen
Laufzeit-Heap.

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) wurden vor und
nach B8 ausgeführt. Die neuen nativen SCT013-Tests prüfen die vier Zuordnungen
mit Kontextindex und die Ablehnung aller 252 übrigen 8-Bit-Werte.
Der erweiterte DMA-Fehlertest bindet den produktiven Plattformheader ein.
Er prüft für alle vier Eingänge die ADC1-Maske, das Abtastmuster und den
wiederholten Aufruf von `begin` sowie die Ablehnung von GPIO 32.

### Zusätzliche Prüfungen außerhalb der regulären Suiten

- Vor und nach B8 wurde `EspSctInput.cpp` mit dem Xtensa-Compileraufruf aus
  B7 ohne `-DENVNODE_SCT_DMA` als einzelne Übersetzungseinheit kompiliert.
  Der vollständige EnvNode-Build verwendete DMA.
- Ein Hosttest mit simuliertem ADC, Timer und Mutex prüfte vor und nach B8
  die vier gleichzeitig belegten Kontexte, die Kanalwahl, doppelte Belegung,
  erneute Initialisierung mit gleichen und abweichenden Parametern sowie
  die Ablehnung aller übrigen GPIO-Werte.
- Vier statische Prüfungen mit dem Xtensa-Compiler verglichen die neue Tabelle
  mit den ADC1-Kanalkonstanten des installierten ESP32-SDK.

### Ergebnisse

| Prüfung | Baseline | B8 |
| --- | ---: | ---: |
| EnvNode native einschließlich SCT013, PortMap, Backup und OTA | 686/686 | 688/688 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| DMA-Fehlersimulation | bestanden | bestanden |
| Nicht-DMA-Hosttest und Einzelkompilierung | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Es gab keine Messung auf realer Hardware, keinen Flashvorgang und kein Release.
