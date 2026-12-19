<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B26–B29 – Hardwarezugriff der Regenfrequenzmessung

Ausgangspunkt ist B25 (`8d66b7c`). Die vier Schritte teilen sich eine
vollständige Baseline und einen Abschlusslauf. Die Tests des Impulszählers
liefen zusätzlich nach jedem Schritt. Die Speicherwerte gelten für den
gesamten Umbau.

[PulseCounter.h](../firmware/lib/EnvNodePlatform/include/PulseCounter.h)
enthält den Classic-Zugriff auf PCNT. [Esp32RainFrequencyInput.cpp](../firmware/src/Esp32RainFrequencyInput.cpp)
bestimmt weiterhin Beginn und Ende des Messfensters und übergibt das Ergebnis
an [rainFrequencyWindow](../firmware/include/RainFrequencyConversion.h).
Das Messfenster bleibt mindestens 250 ms offen. Nach dem Pausieren wird die
Endzeit erfasst. Erst der nächste Aufruf öffnet das folgende Fenster, damit
die Heizungssteuerung zwischen zwei Messungen reagieren kann.

| Schritt | Änderung | Gezielte Gegenprobe |
|---|---|---|
| B26 | Überlaufstatus lesen und löschen | Alle acht Einheiten einzeln auslösen, übrige Bits erhalten |
| B27 | Reservierungen im gemeinsamen Zählerpool verwalten | Acht Eingänge gleichzeitig, neunten ablehnen, freigegebene Einheit erneut belegen |
| B28 | Konfiguration, Rücksetzen, Start, Pause und Abbau kapseln | Flanken, Grenzen, Filter, Ereignisse und Freigabe nach Initialisierungsfehlern prüfen |
| B29 | Zählerstand und Überlauf zusammen auslesen | Lesefehler, negative Werte und gültige Zählungen mit und ohne Überlauf unterscheiden |

Die Reservierungen werden wie bisher in der Hauptschleife verwaltet.
Die Plattform zählt steigende Flanken und verwendet die Zählergrenzen
−1 und 32767. Ein negativer Zählerstand oder SDK-Lesefehler beendet die
Erfassung mit `Failed`. Ein Überlauf ergibt dagegen ein abgeschlossenes
Fenster mit `CounterOverflow`. Der Restwert wird nicht als Frequenz gemeldet.

## Gezielter Hosttest

Aus `firmware/` lässt sich die Prüfung mit einer optionalen Protokolldatei wiederholen.

```sh
python3 -B test/tools/test_rain_pcnt.py --trace .pio/rain-pcnt.trace
```

Der [Hosttest](../firmware/test/tools/test_rain_pcnt.py) kompiliert den
Produktivtreiber mit [simulierten Classic-Registern und SDK-Aufrufen](../firmware/test/tools/pcnt_sdk/MockPcnt.h).
Bei 249999 µs bleibt die Messung offen, bei 250000 µs ergeben 10000 Pulse
40000 Hz. Die Gegenproben umfassen fehlende Pulse, ein verspätetes Fenster,
Fehler beim Einrichten und Wiederöffnen sowie die Freigabe beim Zerstören
eines Eingangs. Eine separate native Probe ohne PCNT bestätigte die Ablehnung
von `begin` und das Ergebnis `Failed` mit `DriverError` bei `poll`.

Das Protokoll erfasst SDK-Aufrufe, Uhrabfragen, die GPIO-Zuordnung und
Schreibmasken zum Löschen des Überlaufs. Vor dem Umbau, nach jedem der
vier Schritte und im Abschlusslauf waren alle 1026 Einträge bytegleich.
Die simulierten Prüfungen ersetzen keine physische Frequenzmessung.

## Gemeinsame Regression

Vor und nach dem Umbau bestanden beide SCT-Hosttests, 31 Python-Profiltests,
sechs Browser-Skripte, die GPIO-Compilerprobe aus B20 und die Slot- und
NC-Prüfungen aller neun Profile. Beide GPIO-Matrizen und die ADC-Zuordnung
für alle 256 Pinwerte sind bytegleich. Die 89 Generatorausgaben entsprechen
weiterhin den SHA-256-Werten aus B15. Unter `docs/site/assets/testboard/v1`
bestehen die fünf bekannten Abweichungen fort.

Die nativen Tests mit `native`, `native_identity_alt` und `testboard_native`
bestanden vor und nach dem Umbau alle 817 Testausführungen. Der PCNT-Hosttest
läuft separat. Beide Classic-Builds (`esp32dev` und `testboard`) waren jeweils
erfolgreich.

## Gemeinsamer Speichervergleich in Byte

| Ziel | Messwert | B25 | B29 | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683545 | 1683661 | +116 |
| | OTA-Datei | 1690144 | 1690256 | +112 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

PlatformIO zeigt für EnvNode gerundet 91,8 Prozent Flash-Belegung an.
Keine Laufzeit-Heapmessung, kein S3-Build, kein Flashen und kein Release.
