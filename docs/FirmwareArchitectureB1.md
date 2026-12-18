<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B1 – Gemeinsame Heap-Abfragen auf ESP32 Classic

Ausgangspunkt ist `classic-pre-s3-refactor` (`054989f`). Die neue Header-Bibliothek
[EnvNodePlatform](../firmware/lib/EnvNodePlatform/include/InternalDataHeap.h)
kapselt zwei Abfragen. `freeInternalHeap8()` liefert die Summe des freien
internen, byteadressierbaren Speichers. `largestInternalHeap8()` liefert den
größten zusammenhängenden freien Block derselben Speicherklasse. Beide verwenden
auf ESP32 die Kombination `MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT`. Damit bleiben
PSRAM und rein wortadressierbare Blöcke ausgeschlossen.

`SystemDiagnostics.cpp` nutzt diese Funktionen für `runtime_health` und
`recorder_test`. Die Feldnamen `free_heap_8bit` und `largest_heap_8bit` bleiben
erhalten. `WebDataHeap.h` delegiert die bisherigen Webfunktionen an dieselbe
Implementierung. Allgemeine Abfragen wie `ESP.getFreeHeap()` an anderen Stellen
bleiben unverändert.

## Speichervergleich

Alle Werte in Byte. Beide Messungen verwenden die Projektkonfiguration
mit espressif32 7.0.1, Board esp32dev und identischem Partitionslayout.
Bei beiden Läufen lagen lokale Build-Protokolle im Firmware-Verzeichnis,
sodass die generierte Build-Kennung jeweils den Git-Status dirty enthielt.

| Anwendung | Messgröße | Baseline | B1 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683569 | 1683569 | 0 |
| EnvNode | OTA-Datei | 1690160 | 1690160 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

PlatformIO setzt 327680 Byte RAM und 1835008 Byte je Anwendungsslot an.
Die OTA-Dateigröße wurde separat an den erzeugten Dateien in `firmware/bin`
ermittelt. Gleiche Größen belegen keine Binäridentität. Freier Heap und
Fragmentierung im Betrieb wurden auf Hardware nicht gemessen.

## Wiederholung im Verzeichnis firmware

```sh
pio run -e esp32dev -e testboard
wc -c bin/envnode-0.10.0.bin bin/tester-0.21.0.bin
pio test -e native -e testboard_native
for suite in test/browser/*.cjs; do node "$suite" || exit 1; done
python3 test/tools/test_sct_dma_recovery.py
```

## Regressionsergebnis

| Prüfung | Baseline | B1 |
| --- | ---: | ---: |
| EnvNode native | 673/673 | 674/674 |
| Tester native | 119/119 | 119/119 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Alle 68 nativen Suiten bestanden. Der zusätzliche Test in
`test_diagnostic_recorder` prüft die Plattformfunktionen und beide Web-Wrapper
mit den Mockwerten 200000 und 100000 Byte. Der bestehende Test für
`runtime_health` prüft jetzt auch den Zahlenwert des größten Blocks.
Es gab keinen Flashvorgang und kein Release.
