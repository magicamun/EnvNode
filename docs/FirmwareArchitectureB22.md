<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B22 – DMA-Datenformat für SCT

Ausgangspunkt ist B21 (`f7c3f99`). [AdcDmaFormat.h](../firmware/lib/EnvNodePlatform/include/AdcDmaFormat.h)
kapselt das SDK-Ausgabeformat, die Größe eines DMA-Messwerts und die
Dekodierung in Kanalnummer und ADC-Rohwert. Der Classic-Code verwendet
weiterhin TYPE1 und liest das SDK-Wort per `memcpy`. Eine statische Prüfung
stellt die erwartete Größe von zwei Byte sicher.

[EspSctDmaInput.cpp](../firmware/src/EspSctDmaInput.cpp) setzt das Format
beim Konfigurieren des Controllers. Blocklängenprüfung, Schrittweite und
Zeitgrenze für das Auslesen verwenden dieselbe Messwertgröße. Der Treiber
prüft weiterhin den Kanal und verwirft ungültige Messfenster. Abtastrate,
Kalibrierung, Filter, RMS-Auswertung, Wiederanlauf und OTA-Pause bleiben
unverändert. Start, Stopp und Speicherverwaltung der DMA-Hardware verwenden
weiterhin die bisherigen SDK-Aufrufe.

## Hosttests

Aus `firmware/` führt `python3 -B test/tools/test_sct_dma_recovery.py`
den [Test](../firmware/test/tools/test_sct_dma_recovery.py) mit simulierten
SDK-Aufrufen aus. Für alle 65.536 Classic-Wörter stimmen die Ergebnisse mit
dem bisherigen Zugriff auf die nachgebildeten SDK-Bitfelder und einer
unabhängigen Prüfung der vier Kanal- und zwölf Datenbits überein.

Die Gegenprobe ersetzt das Format im Hosttest durch eine synthetische
Vier-Byte-Struktur mit eigener Formatkennung und anderer Byteanordnung.
Die Zeitgrenze ergibt sich ganzzahlig aus 8192 Byte Puffer, 20000 Messwerten
pro Sekunde und der jeweiligen Messwertgröße.

| Format | Byte je Messwert | Letzter erlaubter Zeitabstand | Fehler ab |
|---|---:|---:|---:|
| Classic TYPE1 | 2 | 203 ms | 204 ms |
| Synthetisch | 4 | 101 ms | 102 ms |

Für beide Formate prüft der Test die Formatwahl, den falschen Kanal 6
statt 7, einen um einen halben Messwert verkürzten Block und die Zeitgrenze.
Nach jedem dieser Fehler bleibt das Ergebnis nach 19999 neuen Messwerten
ungültig. Erst der 20000. neue Messwert schließt das Fenster ab.
Die bisherigen Classic-Tests für Lese- und Startfehler, Wiederanlauf
und Pause beim OTA-Upload bestehen ebenfalls.

## Regression gegen B21

Vor und nach B22 bestanden 31 Python-Profiltests, sechs Browser-Skripte,
die GPIO-Compilerprobe aus B20 sowie die Slot- und NC-Prüfungen aller neun
Profile. ADC-Zuordnungen für alle 256 Pinwerte und beide GPIO-Matrizen
sind bytegleich. Die 89 Generatorausgaben entsprechen weiterhin den
SHA-256-Werten aus B15. Die fünf bekannten Abweichungen unter
`docs/site/assets/testboard/v1` bestehen fort.

Die nativen Tests mit `native`, `native_identity_alt` und `testboard_native`
bestanden vor und nach dem Umbau alle 817 Testausführungen. Die zusätzlichen
DMA-Gegenproben laufen separat über das Python-Skript. Beide Classic-Builds
(`esp32dev` und `testboard`) waren jeweils erfolgreich.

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
