<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B7 – Monotone Mikrosekundenzeit auf ESP32 Classic

Ausgangspunkt ist der B6-Commit `edf8979`.
[MonotonicTime.h](../firmware/lib/EnvNodePlatform/include/MonotonicTime.h)
kapselt den Aufruf von `esp_timer_get_time()`. Die Funktion
`monotonicTimeUs()` gibt die vorzeichenbehaftete 64-Bit-Zeit unverändert zurück.
So lassen sich lange Laufzeiten ohne reale Wartezeit prüfen. Ein 32-Bit-Zähler
würde in Mikrosekunden bereits nach ungefähr 72 Minuten überlaufen.

Der Regen-Treiber liest Start, Prüfzeit und Ende weiterhin getrennt aus.
Der SCT-Pfad ohne DMA nutzt dieselbe Zeitquelle für Abstände zwischen
Abtastungen und die Fensterdauer. Er benötigt `esp_timer.h` weiterhin für
die aktiven Timer. Timerverwaltung, Callback-Ablauf, SCT-DMA, Boost-Abschaltung,
`millis()`, `micros()` und Systemzeit blieben unverändert.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Lokale Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline edf8979 | B7 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683585 | 1683585 | 0 |
| EnvNode | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

Die OTA-Dateien wurden separat gemessen. Die Werte erlauben keine Aussage
über Binäridentität oder Laufzeit-Heap.

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) wurden vor und
nach B7 ausgeführt. Die neuen Tests in `test_system_info` kontrollieren den
Rückgabetyp, den Wert 5000000000000 µs und den Schritt von 4294967295 auf
4294967296 µs mit einer steuerbaren Testuhr.

Ein zusätzlicher C++11-Hosttest kompilierte vor und nach B7 den Classic-Pfad
von `Esp32RainFrequencyInput.cpp` mit simuliertem Timer und Impulszähler.
Für jeden Startwert begann jeder Fall mit einem neuen Fenster und 10000
simulierten Impulsen. Bei abgeschlossenen Fenstern wurden auch die Zeitstempel
und die Gültigkeit geprüft.

| Start in µs | +249999 µs | +250000 µs | +250001 µs |
| ---: | --- | --- | --- |
| 0 | Pending | Window | Window |
| 4294842296 | Pending | Window | Window |
| 5000000000000 | Pending | Window | Window |

Für die separate SCT-Prüfung lieferte `pio run -e esp32dev -t compiledb`
den Xtensa-Compileraufruf für `EspSctInput.cpp`. Vor und nach B7 wurde
dieser mit entferntem `-DENVNODE_SCT_DMA` und eigener Objektdatei ausgeführt.
`nm -C` bestätigte jeweils die Implementierung von `EspSctInput::begin`
und den Verweis auf `esp_timer_get_time`. Die Prüfung ohne DMA umfasste
nur diese Übersetzungseinheit. Der vollständige EnvNode-Build nutzte DMA.

| Prüfung | Baseline | B7 |
| --- | ---: | ---: |
| EnvNode native einschließlich Regen, SCT013 und OTA | 684/684 | 686/686 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Regen-Grenzfälle im separaten Hosttest | 9/9 | 9/9 |
| SCT-Kompilierung ohne DMA | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Die Messung auf realer Hardware steht aus. Es gab keinen Flashvorgang und kein Release.
