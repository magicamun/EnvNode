<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B23 – Hardwaresteuerung der SCT-DMA

Ausgangspunkt ist B22 (`88373de`). [AdcDmaControl](../firmware/lib/EnvNodePlatform/include/AdcDmaControl.h)
übernimmt für den ESP32 Classic die Initialisierung, Konfiguration, den
Start, das Stoppen und die Freigabe des ADC-DMA-Controllers. Die beiden
Zustände für initialisierte und laufende Hardware liegen in einer statisch
angelegten, nicht kopierbaren Instanz. Der Umbau erfordert weder eine
virtuelle Schnittstelle noch eine zusätzliche Heap-Allokation.

[EspSctDmaInput.cpp](../firmware/src/EspSctDmaInput.cpp) entscheidet
weiterhin über den Zeitpunkt von Start, Wiederanlauf und OTA-Pause.
Der direkte Leseaufruf `adc_digi_read_bytes` bleibt dort. Messfenster,
Kalibrierung, Filter, RMS-Auswertung und das Datenformat aus B22 bleiben
unverändert.

## Vergleich der SDK-Aufrufe

Die [Fehlerinjektion](../firmware/test/tools/test_sct_dma_recovery.py)
läuft aus `firmware/` mit `python3 -B test/tools/test_sct_dma_recovery.py`.
Die neuen Prüfungen wurden zuerst gegen den bisherigen Treiber und dann
gegen die ausgelagerte Steuerung ausgeführt. Die simulierten SDK-Funktionen
prüfen unter anderem die Kanalmaske, ADC1, 12 Bit, Dämpfung, Ausgabeformat,
20000 Messwerte pro Sekunde, 8192 Byte Puffer, 256 Konversionen pro
Interrupt und das aktivierte Konversionslimit von 250.

| Fehler oder Übergang | Erwartetes und beobachtetes Verhalten |
|---|---|
| Initialisierung scheitert | Kein Konfigurieren, Starten oder Freigeben |
| Konfiguration beim ersten Start scheitert | Freigabe ohne Stoppen |
| Start scheitert | Initialisierte Hardware wird ohne Stoppen freigegeben |
| Stoppen scheitert bei OTA-Pause | Pause meldet Fehler, nächster Start versucht Stoppen und Freigabe erneut |
| Stoppen meldet `ESP_ERR_INVALID_STATE` | Freigabe wird fortgesetzt |
| Freigabe scheitert | Beim nächsten Start wird nur die ausstehende Freigabe wiederholt |
| Konfiguration beim Wiederanlauf scheitert | Nach 4999 ms kein neuer Versuch, nach 5000 ms Freigabe und Neustart |

Eine zusätzliche Hostprobe protokollierte die Reihenfolge aller sechs
simulierten `adc_digi_*`-Aufrufe einschließlich Lesen. Beim Vergleich des
B22-Quelltexts aus Git mit B23 waren die Folgen je Format bytegleich.

| Testlauf | SDK-Aufrufe je Stand | Davon Lesen |
|---|---:|---:|
| Classic | 638 | 496 |
| Synthetisches Vier-Byte-Format | 627 | 529 |

Diese Probe prüft die Software mit simuliertem SDK. Das Zeitverhalten der
physischen DMA-Hardware wurde nicht gemessen.

## Regression

Vor und nach B23 bestanden die 31 Python-Profiltests, sechs Browser-Skripte,
die GPIO-Compilerprobe aus B20 sowie die Slot- und NC-Prüfungen aller neun
Profile. Die ADC-Zuordnung für alle 256 Pinwerte und beide GPIO-Matrizen
sind bytegleich. Die 89 Generatorausgaben entsprechen weiterhin den
SHA-256-Werten aus B15. Unter `docs/site/assets/testboard/v1` bestehen die
fünf bekannten Abweichungen fort.

Die nativen Tests mit `native`, `native_identity_alt` und `testboard_native`
bestanden vor und nach dem Umbau alle 817 Testausführungen. Die zusätzlichen
Fehlerproben laufen separat im DMA-Hosttest. Beide Classic-Builds
(`esp32dev` und `testboard`) waren jeweils erfolgreich.

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683549 | 1683545 | −4 |
| | OTA-Datei | 1690144 | 1690144 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Laufzeit-Heapmessung, kein S3-Build, kein Flashen und kein Release.
