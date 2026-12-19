<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B25 – Gemeinsame ADC-Kalibrierung für SCT

Ausgangspunkt ist B24 (`7155eae`). [AdcCalibration](../firmware/lib/EnvNodePlatform/include/AdcCalibration.h)
kapselt den SDK-Kalibrierzustand und die Umrechnung von Rohwerten in Millivolt.
Die Classic-Parameter bleiben ADC1, 12 dB Dämpfung, 12 Bit Auflösung und
1100 mV als Rückfallwert für die Referenzspannung.

Der [Timer-Treiber](../firmware/src/EspSctInput.cpp) hält eine Instanz pro
Kanalkontext. Nach erfolgreicher ADC-Konfiguration initialisiert er sie vor
dem Timerstart. Er ersetzt negative Leseergebnisse weiterhin durch null und
rechnet jeden Messwert vor der Fensterbildung einzeln um.

Der [DMA-Treiber](../firmware/src/EspSctDmaInput.cpp) behält eine Instanz
für den SCT-Slot. Er initialisiert sie beim erfolgreichen Einrichten des
Eingangs. Wie bisher bildet er zunächst den gerundeten Mittelwert von zehn
Rohwerten und rechnet diesen einmal in Millivolt um. Filter, RMS-Auswertung,
Fehlerbehandlung und OTA-Pause bleiben unverändert.

## Kalibrierproben

Aus `firmware/` lassen sich beide Hosttests wiederholen.

```sh
python3 -B test/tools/test_sct_timer_calibration.py
python3 -B test/tools/test_sct_dma_recovery.py
```

Der [SDK-Ersatz](../firmware/test/tools/sct_sdk/esp_adc_cal.h) prüft die vier
Parameter und verwendet die ganzzahlige Testfunktion `raw * raw / 1600`.
Diese nichtlineare Funktion macht die Reihenfolge der Mittelwertbildung
und Umrechnung überprüfbar. Die Proben belegen das Softwareverhalten.
Die physische Messgenauigkeit und die Kalibrierdaten konkreter Chips
wurden nicht gemessen.

- Beide Treiber bestanden vor und nach B25 die Prüfung aller 4096 Rohwerte.
- Der Timer-Test wechselt zwischen zwei Kanälen und prüft die getrennten
  Kalibrierzustände sowie das Verhalten bei einem negativen ADC-Lesewert.
- Der DMA-Test prüft zusätzlich die Rundung von 1000,4 auf 1000 und
  1000,5 auf 1001. Vor dem zehnten Rohwert darf keine Umrechnung erfolgen.
- Eine fehlgeschlagene Einrichtung führt in beiden Tests zu keiner
  Kalibrierung. Ein erneuter identischer Aufruf von `begin` behält den Zustand.

Eine zusätzliche instrumentierte Hostprobe verglich den Quelltext aus
`7155eae` mit B25. Die Protokolle der Initialisierungen und Umrechnungen
einschließlich Kontextnummer, Rohwert und simuliertem Ergebnis waren
bytegleich. Der Timer-Lauf ergab 4099 Einträge, die beiden DMA-Formate
zusammen 26453 Einträge.

## Regression

Vor und nach B25 bestanden die DMA-Fehlerinjektion, 31 Python-Profiltests,
sechs Browser-Skripte, GPIO-Compilerprobe aus B20 sowie Slot- und NC-Prüfung
aller neun Profile. Beide GPIO-Matrizen und die ADC-Zuordnung für alle
256 Pinwerte sind bytegleich. Die 89 Generatorausgaben entsprechen weiterhin
den SHA-256-Werten aus B15. Unter `docs/site/assets/testboard/v1` bestehen
die fünf bekannten Abweichungen fort.

Die nativen Tests mit `native`, `native_identity_alt` und `testboard_native`
bestanden vor und nach dem Umbau alle 817 Testausführungen. Die zusätzlichen
Kalibrierproben laufen separat. Beide Classic-Builds (`esp32dev` und
`testboard`) waren jeweils erfolgreich. Das EnvNode-Build nutzt DMA.
Der alternative Timer-Pfad wurde mit dem simulierten SDK auf dem Host geprüft.

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683545 | 1683545 | 0 |
| | OTA-Datei | 1690144 | 1690144 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Laufzeit-Heapmessung, kein S3-Build, kein Flashen und kein Release.
