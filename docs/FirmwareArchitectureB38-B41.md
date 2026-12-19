<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B38–B41 – Auswahl der Hardwaretreiber

Die Baseline ist der unveränderte Commit `9f61b56` (B37).
[ProcessorPlatform.h](../firmware/lib/EnvNodePlatform/include/ProcessorPlatform.h)
bestimmt den Prozessor. [DriverSelection.h](../firmware/lib/EnvNodePlatform/include/DriverSelection.h)
legt fest, welche Implementierungen EnvNode für diesen Prozessor bereitstellt.
Boardfreigaben, GPIO-Fähigkeiten und ADC-Kanäle bleiben unverändert.

| Treiber | ESP32 Classic | ESP32-S3 | Verhalten ohne Implementierung |
|---|---|---|---|
| ADC-Kalibrierung | Classic | offen | Übersetzung bei Anforderung abweisen |
| SCT-DMA-Steuerung und Datenformat | Classic | offen | Übersetzung bei Anforderung abweisen |
| PCNT-Regenfrequenzmessung | Classic | offen | Start scheitert, Abfrage liefert Fehler |

## Gezielte Prüfungen

- **B38** – Die Auswahlmatrix wird mit expliziten Hostmodellen und simulierten
  SDK-Zielangaben geprüft. Die Tester-Rolle ändert die Treiberauswahl nicht.
- **B39** – [AdcCalibration.h](../firmware/lib/EnvNodePlatform/include/AdcCalibration.h)
  bindet die SDK-Kalibrierung erst nach der Auswahl ein. Timer- und DMA-Hosttests
  bestanden. Die S3-Hostprobe scheitert wie erwartet mit der Kalibrierungsdiagnose.
- **B40** – [AdcDmaControl.h](../firmware/lib/EnvNodePlatform/include/AdcDmaControl.h)
  und [AdcDmaFormat.h](../firmware/lib/EnvNodePlatform/include/AdcDmaFormat.h)
  verwenden dieselbe Auswahl. Der DMA-Test prüft Classic und ein synthetisches
  Format, Fehlerbehandlung, Wiederanlauf und OTA-Pause. Auch bei gesetztem
  `ENVNODE_SCT_DMA` weisen beide Header die S3-Hostprobe gezielt ab.
- **B41** – [PulseCounter.h](../firmware/lib/EnvNodePlatform/include/PulseCounter.h)
  aktiviert PCNT nur mit passendem Treiber und Arduino-Umgebung. Alle 1026
  Ereignisse des simulierten Classic-Aufrufs entsprechen byteweise der Baseline.
  Ohne Zähler liefert `begin()` false und `poll()` meldet `Failed` mit
  `DriverError`. Das prüft der Test auch mit einem zuvor gültigen Ergebnis.

## Wiederholung aus dem Verzeichnis firmware

```sh
for t in test/tools/test*.py; do python3 -B "$t" || exit 1; done
for t in test/browser/*.cjs; do node "$t" || exit 1; done
python3 -B scripts/generate_hardware_profiles.py --check-module-slots
python3 -B scripts/generate_hardware_profiles.py --check-gpio-nc
pio test -e native -e native_identity_alt -e testboard_native
pio run -e esp32dev -e testboard
```

Der [Plattformtest](../firmware/test/tools/test_processor_platform.py) nutzt
einen C++11-Hostcompiler. Es gibt kein neues Firmwareziel für den S3.

## Regression und Speichervergleich in Byte

Vor und nach dem Umbau bestanden 817 von 817 nativen Testausführungen,
sechs Browser-Skripte, 31 Profiltests, vier Exporttests, die SCT- und PCNT-
Hosttests und beide Classic-Builds. Die Plattformtests stiegen von fünf auf
neun. Beide GPIO-Matrizen, DevKitC-Freigaben, SCT-Routen und PCNT-Ablauf
blieben bytegleich. Slot- und NC-Prüfungen bestanden für neun Profile.
Alle 89 Generatorausgaben entsprechen den SHA-256-Werten aus B15.
Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1`
bestehen fort. Die abschließenden OTA-Exporte stimmen byteweise mit den
Build-Dateien überein. Die Hostprüfung wies bei beiden Anwendungen alle
65535 abweichenden Chip-IDs vor und nach dem Umbau ab.

| Ziel | Messwert | Baseline B37 | B41 | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1684321 | 1684337 | +16 |
| | OTA-Datei | 1690912 | 1690928 | +16 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1452193 | 1452209 | +16 |
| | OTA-Datei | 1458784 | 1458800 | +16 |

Die Build-Kennung änderte sich bei beiden Anwendungen von
`+684.g9f61b56` auf `+684.g9f61b56.dirty`. Die Differenzen enthalten
diese Metadaten. Ihr Anteil wurde nicht separat gemessen.
Keine Laufzeit-Heapmessung oder Hardwareprüfung. Kein S3-Build,
kein Flashen und kein Release.
