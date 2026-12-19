<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B34–B37 – GPIO und ADC für Classic und ESP32-S3

Ausgangspunkt ist B33 (`b90b7ac`). Beide Firmwareziele bleiben auf Classic.
Für den S3 gibt es Prozessordaten und native Prüfungen. Die Verdrahtung
von Sense Uno S3, Modulreservierungen und S3-Treiber sind noch offen.

## B34 – Auswahl der Prozessorplattform

[ProcessorPlatform.h](../firmware/lib/EnvNodePlatform/include/ProcessorPlatform.h)
wertet im Arduino-Build die SDK-Zielangabe aus. Hosttests wählen explizit
`ENVNODE_NATIVE_CLASSIC` oder `ENVNODE_NATIVE_S3`. Weder die Tester-Rolle
noch die DevKitC-Belegung bestimmen den Chip. Die Hostproben prüfen beide
Auswahlwege sowie fehlende, unbekannte und widersprüchliche Angaben.
Eine zusätzliche Probe weist die Kombination S3 und Classic-DevKitC ab.

## B35 – GPIO-Fähigkeiten

[GpioCapabilities.h](../firmware/lib/EnvNodePlatform/include/GpioCapabilities.h)
enthält die physischen Masken. Die Classic-Builds prüfen die verwendeten
Ein- und Ausgänge zusätzlich gegen die SDK-Masken. Die S3-Werte folgen
der [GPIO-Tabelle von Espressif](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html).

| Merkmal | Classic | ESP32-S3 |
|---|---|---|
| Digitale Eingänge | 0–19, 21–23, 25–27, 32–39 | 0–21, 26–48 |
| Ausgänge und interne Pull-ups | wie Eingänge ohne 34–39 | wie Eingänge |
| ADC1 nach Kanal ab 0 | 36, 37, 38, 39, 32, 33, 34, 35 | 1–10 |
| ADC2 nach Kanal ab 0 | 4, 0, 2, 15, 13, 12, 14, 27, 25, 26 | 11–20 |

Die Tabelle erteilt keine Boardfreigabe. Flash, PSRAM, USB, Strapping
und tatsächlich herausgeführte Pins sind beim konkreten Ziel zu prüfen.
Alle 256 Classic-Pinwerte einschließlich der DevKitC-Freigaben stimmen
mit der Baseline überein. Für S3 prüft eine Hostprobe alle 256 Werte
einschließlich der Lücke 22–25 und der Werte außerhalb der 64-Bit-Maske.

## B36 – ADC-Zuordnung

[ProcessorAdc.h](../firmware/lib/EnvNodePlatform/include/ProcessorAdc.h)
liefert physische Einheit und Kanal. Der separate Abgleich mit den beiden
lokalen SDK-Dateien `soc/adc_channel.h` ergab 18 bzw. 20 Treffer ohne
Abweichung. Für die PortMap bleibt die Analogeignung auf ADC1 begrenzt.
Classic verwendet für SCT weiterhin GPIO34, 35, 36, 39 in dieser Reihenfolge
mit Kontextindex 0–3. Ein Compile-Time-Test sichert die Reihenfolge.
Die SCT-Timer- und DMA-Hosttests bestanden. Für S3 fehlt bewusst die
Treiberfreigabe. Ein Negativtest verhindert die Übernahme der Classic-Routen.

## B37 – Vergleich mit dem Profilgenerator

[test_processor_platform.py](../firmware/test/tools/test_processor_platform.py)
vergleicht die C++-Ergebnisse mit [gpio_platforms.py](../firmware/scripts/gpio_platforms.py).
Alle 512 Kombinationen aus Prozessor und Pinwert stimmen für Eingang,
Ausgang, Pull-up, ADC1-Eignung, ADC-Verfügbarkeit, Einheit und Kanal überein.
Der S3-Datensatz enthält keine Boardreservierungen und kein Hardwareprofil.

Wiederholung aus `firmware/` mit C++11-Hostcompiler und PlatformIO

```sh
for t in test/tools/test*.py; do python3 -B "$t" || exit 1; done
for t in test/browser/*.cjs; do node "$t" || exit 1; done
python3 -B scripts/generate_hardware_profiles.py --check-module-slots
python3 -B scripts/generate_hardware_profiles.py --check-gpio-nc
pio test -e native -e native_identity_alt -e testboard_native
pio run -e esp32dev -e testboard
```

## Regression und Speichervergleich in Byte

Vorher und nachher bestanden alle 817 nativen Testausführungen, sechs
Browser-Skripte, 31 Python-Profiltests, vier Exporttests, beide SCT-Hosttests
und der PCNT-Test. Hinzu kamen fünf Prozessor-Tests. Beide GPIO-Matrizen,
die Classic-SCT-Zuordnungen und 1026 PCNT-Ereignisse blieben bytegleich.
Slot- und NC-Prüfungen bestanden für neun Profile. Alle 89 Generatorausgaben
entsprechen den SHA-256-Werten aus B15. Beim Vergleich mit den Dateien
im Repository bleiben die fünf bekannten Differenzen unter
`docs/site/assets/testboard/v1` bestehen.

Beide Classic-Builds bestanden in beiden Läufen. Die abschließenden lokalen
OTA-Exporte stimmen byteweise mit den Build-Dateien überein. Für beide
Images wurden alle 65535 abweichenden Chip-IDs im Header abgewiesen.

| Ziel | Messwert | Baseline B33 | B37 | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1684301 | 1684337 | +36 |
| | OTA-Datei | 1690896 | 1690928 | +32 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1452193 | 1452209 | +16 |
| | OTA-Datei | 1458784 | 1458800 | +16 |

Die frische Baseline enthält die Kennung `+683.gb90b7ac`, die Abschlussdateien
enthalten `+683.gb90b7ac.dirty`. Die Differenzen schließen Build-Metadaten
und Ausrichtung ein. Deren Anteil wurde nicht separat gemessen.
Keine Laufzeit-Heapmessung oder Hardwareprüfung. Kein S3-Build, kein Flashen
und kein Release.
