<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B15 – GPIO-Plattformbeschreibung im Profilgenerator

Ausgangspunkt ist B14 (`21e3630`). Die unveränderliche Beschreibung
[`GpioPlatform`](../firmware/scripts/gpio_platforms.py) enthält getrennte
Mengen für Eingänge, Ausgänge, interne Pull-ups, Analogbereich und zulässige
PortMap-Pins. Für Classic entsprechen die Pull-ups weiterhin der Ausgangsmaske.
Der Analogbereich 32 bis 39 beschreibt die bisherige B9-Regel. Zusätzlich
greift die PortMap-Freigabe, die etwa GPIO 37 und 38 ausschließt.

Der [Generator](../firmware/scripts/generate_hardware_profiles.py) verwendet
je Durchlauf eine Plattform für das Einlesen, die Rollenprüfung, die GPIO-
und NC-Matrizen sowie die Prüfung vor der Ausgabe. Die Boardprofile bestimmen
weiterhin die konkrete Belegung und die angebotenen Fähigkeiten. Die CLI
verwendet unverändert Classic. Es gibt keine S3-Zuordnung oder Änderung am
Profilformat, an der Firmware oder am EEPROM.

Für unzulässige interne Pull-ups meldet der Generator jetzt gezielt
`no internal pull-up`. Welche Classic-Profile zulässig sind, bleibt gleich.

## Regression

Die [Python-Tests](../firmware/test/tools/test_gpio_profiles.py) bestehen vor
dem Umbau mit 24 und danach mit 29 Fällen. Ein Test fixiert die Classic-Mengen.
Vier weitere verwenden synthetische Abweichungen für GPIO 48, den Analogbereich,
die unabhängige Pull-up-Prüfung und eine gesperrte CS-Leitung. Letztere muss
auch bei bereits eingelesenen Profilen die Generierung verhindern.

- Alle neun Profile bestehen Slot- und NC-Prüfung.
- GPIO- und NC-Matrix sind jeweils bytegleich zur Baseline.
- Die SHA-256-Werte aller 89 Generatorausgaben sind unverändert. Alle neun
  JSON- und neun PortMap-Dateien stimmen mit dem Hardwarekatalog überein.
- Im globalen Dateiabgleich bleiben die fünf bekannten Abweichungen unter
  `docs/site/assets/testboard/v1` (vier fehlende Dateien und der Katalog).
- Alle sechs Browser-Skripte und die DMA-Fehlerinjektion bestehen in beiden Läufen.
- Vor und nach B15 bestehen alle 810 nativen Tests in 69 Suiten
  (`native`, `testboard_native`) und beide Builds (`esp32dev`, `testboard`).

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683573 | 1683573 | 0 |
| | OTA-Datei | 1690160 | 1690160 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Messung des Laufzeit-Heaps, kein Flashen und kein Release.
