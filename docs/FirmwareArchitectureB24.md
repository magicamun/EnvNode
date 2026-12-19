<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B24 – Nicht blockierendes Auslesen der SCT-DMA

Ausgangspunkt ist B23 (`f7a49d2`). [AdcDmaControl](../firmware/lib/EnvNodePlatform/include/AdcDmaControl.h)
übernimmt mit `readAvailable` den letzten direkten DMA-Aufruf aus dem
[SCT-Treiber](../firmware/src/EspSctDmaInput.cpp). Die Methode ruft
`adc_digi_read_bytes` genau einmal mit Wartezeit null auf. Das Ergebnis
enthält den Status, die Anzahl verwendbarer Bytes und den ursprünglichen
SDK-Rückgabecode.

| SDK-Ergebnis | Status | Verhalten im Treiber |
|---|---|---|
| Erfolg mit Daten | `DataAvailable` | Blocklänge und Kanal prüfen, gültige Messwerte verarbeiten |
| Erfolg mit null Bytes oder Timeout | `NoData` | Aktuellen Lesezyklus ohne zusätzlichen Fehler beenden |
| Sonstiger Fehler | `Error` | Fehler zählen, Code speichern, Fenster verwerfen und Wiederanlauf anfordern |

Der Treiber behält den ausgerichteten 512-Byte-Puffer und das Limit von
32 Aufrufen pro Durchlauf. Er entscheidet weiterhin über die Gültigkeit
des Messfensters und den Wiederanlauf. Die ADC-Kalibrierung greift weiterhin
direkt auf das ESP-SDK zu.

## Regression gegen B23

Der [DMA-Hosttest](../firmware/test/tools/test_sct_dma_recovery.py) läuft
aus `firmware/` mit `python3 -B test/tools/test_sct_dma_recovery.py`.
Die zusätzlichen Prüfungen liefen zunächst im Speicher gegen den unveränderten
B23-Treiber und anschließend gegen B24. Sie prüfen für beide Formate die
Wartezeit, Puffergröße und die auf null gesetzte Byteanzahl bei jedem Aufruf.

- Timeout und erfolgreiche Leerrückgabe beenden den Durchlauf nach einem Aufruf.
- Bei 32 vollen Blöcken plus einem Messwert bleibt dieser für den nächsten Durchlauf stehen.
- Fehlercode 73 bleibt in der Diagnose erhalten. Ein erfolgreicher Wiederanlauf löst im selben Durchlauf keinen neuen Lesezugriff aus.
- Ein halber Messwert gilt als Längenfehler und überschreibt den letzten Lesefehler nicht.

Eine zusätzliche Hostprobe protokollierte die Reihenfolge aller sechs
simulierten DMA-SDK-Aufrufe. Die Folgen waren je Format bytegleich.
Die erweiterten Tests erklären die gegenüber B23 höhere Anzahl.

| Testformat | Aufrufe vorher / nachher | Davon Lesen vorher / nachher |
|---|---:|---:|
| Classic | 687 / 687 | 535 / 535 |
| Synthetisches Vier-Byte-Format | 676 / 676 | 568 / 568 |

Die 31 Python-Profiltests, sechs Browser-Skripte, GPIO-Compilerprobe aus
B20 und die Slot- und NC-Prüfungen aller neun Profile bestanden in beiden
Läufen. Die ADC-Zuordnung für alle 256 Pinwerte und beide GPIO-Matrizen
sind bytegleich. Alle 89 Generatorausgaben entsprechen den SHA-256-Werten
aus B15. Unter `docs/site/assets/testboard/v1` bestehen die fünf bekannten
Abweichungen fort.

Die nativen Tests mit `native`, `native_identity_alt` und `testboard_native`
bestanden vor und nach dem Umbau alle 817 Testausführungen. Der DMA-Hosttest
läuft separat. Beide Classic-Builds (`esp32dev` und `testboard`) waren
jeweils erfolgreich.

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683545 | 1683545 | 0 |
| | OTA-Datei | 1690144 | 1690144 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Laufzeit-Heapmessung oder physische DMA-Prüfung. Kein S3-Build,
kein Flashen und kein Release.
