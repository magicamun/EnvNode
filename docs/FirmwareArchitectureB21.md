<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B21 – ADC-Kanalzuordnung für SCT

Ausgangspunkt ist B20 (`18b7f3c`). Aufbauend auf [B8](FirmwareArchitectureB8.md)
sind die Suche und die Classic-Zuordnung getrennt.

- [AdcChannelLookup.h](../firmware/lib/EnvNodePlatform/include/AdcChannelLookup.h)
  sucht in der übergebenen Tabelle. Die Arraylänge steht zur Übersetzungszeit
  fest. Bei einem Treffer liefert die Suche Einheit, Kanal und auf Wunsch
  den Tabellenindex. Bei einem Fehlschlag bleiben die Ausgaben unverändert.
- [ClassicAdcChannels.h](../firmware/lib/EnvNodePlatform/include/ClassicAdcChannels.h)
  enthält die vier bisher für SCT unterstützten Zuordnungen in stabiler Reihenfolge.
- [AdcChannelMap.h](../firmware/lib/EnvNodePlatform/include/AdcChannelMap.h)
  wählt die Tabelle über das SDK-Prozessorziel. Native Tests und die
  DMA-Fehlerinjektion verwenden Classic. Eine Compilerprobe mit einem
  unbekannten ESP32-Ziel ohne Zuordnung löste den vorgesehenen Fehler aus.

Die beiden SCT-Treiber verwenden weiterhin `resolveAdcChannel()`. Der
Timer-Treiber dimensioniert seine Kontexte mit `AdcChannelMap::Count`.
Beide Treiber akzeptieren wie bisher ausschließlich ADC1. Die Boardfreigaben,
Messverfahren und EEPROM-Daten bleiben unverändert.

## Vergleich gegen B20

| GPIO | ADC-Einheit | Kanal | Kontextindex |
|---:|---:|---:|---:|
| 34 | 1 | 6 | 0 |
| 35 | 1 | 7 | 1 |
| 36 | 1 | 0 | 2 |
| 39 | 1 | 3 | 3 |

Die Protokolle einer C++11-Hostprobe vor und nach dem Umbau sind bytegleich.
Sie enthalten für jeden GPIO-Wert von 0 bis 255 das Ergebnis, die Einheit,
den Kanal und den Index. Bei allen 252 Werten ohne Treffer blieben die drei
mit 255 initialisierten Ausgabewerte unverändert.

Der [zusätzliche native Test](../firmware/test/test_sct013/test_main.cpp)
verwendet zwei synthetische Einträge. Er prüft GPIO39 mit geänderter
Einheit, Kanalnummer und Position sowie GPIO7 als neuen Eintrag. GPIO34
fehlt in dieser Tabelle. Die Probe prüft außerdem den Aufruf ohne Index
und die unveränderte Classic-Auswahl.

## Regression

Vor und nach B21 bestanden alle 31 Python-Tests, sechs Browser-Skripte,
DMA-Fehlerinjektion, die GPIO-Compilerprobe aus B20 und die Slot- und
NC-Prüfungen aller neun Profile. Beide GPIO-Matrizen sind bytegleich.
Alle 89 Generatorausgaben entsprechen den SHA-256-Werten aus B15.
Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1`
bestehen weiter.

Die nativen Läufe mit `native`, `testboard_native` und `native_identity_alt`
bestanden vor dem Umbau alle 816 und danach alle 817 Testausführungen.
Beide Classic-Builds (`esp32dev` und `testboard`) waren jeweils erfolgreich.

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683549 | 1683549 | 0 |
| | OTA-Datei | 1690144 | 1690144 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Laufzeit-Heapmessung, kein S3-Build, kein Flashen und kein Release.
