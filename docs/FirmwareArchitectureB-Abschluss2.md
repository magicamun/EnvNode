<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B-Abschluss 2 – Hardwareziel und Profilgenerator

Ausgangspunkt ist B-Abschluss 1 (`9967083`). Ein Hardwareziel beschreibt
ein konkretes Pinout einschließlich der Reservierungen und der Verdrahtung,
die bereits vor dem Lesen des EEPROMs bekannt sein muss.

| Ebene | Zuständigkeit |
|---|---|
| Prozessor | Physische GPIOs, Ein- und Ausgangsfähigkeit, Pull-ups und ADC-Kanäle |
| Hardwareziel | Prozessorreferenz, nicht herausgeführte Pins, Reservierungen und I²C0-Startpins |
| Boardprofil | Zielreferenz, tatsächlich verdrahtete Anschlüsse, Modulslots und NC-Kontakte |
| Generator | Zielauflösung je Profil, Validierung, gruppierte Matrizen und C++-Konstanten |

## Classic

Alle neun bestehenden Profile verweisen mit `hardwareTarget` auf
[classic-devkitc-wroom-38](../firmware/hardware-targets/classic-devkitc-wroom-38.json).
Die Definition reserviert GPIO1/3 für UART0 und GPIO6–11 für Flash.
GPIO37/38 sind am Ziel nicht herausgeführt. Die Auswahl der konkreten
Anschlüsse bleibt beim Boardprofil. Ein technisch nutzbarer Pin wird
durch die Zieldefinition allein noch nicht zu einem Boardanschluss.

[PlatformIO](../firmware/platformio.ini) wählt für EnvNode
`ENVNODE_TARGET_CLASSIC_DEVKITC_WROOM_38`. Dieser Schalter ersetzt
`ENVNODE_TARGET_CLASSIC_DEVKITC`. Die bisherigen produktiven Build-Flags
für SDA und SCL entfallen. Der generierte
[Header](../firmware/lib/EnvNodePlatform/include/HardwareTargets.generated.h) liefert die Masken
und die Startpins. Genau ein bekanntes Ziel muss ausgewählt sein und zum
Prozessor passen. Das EEPROM wird weiterhin auf I²C0 an Adresse 0x50
erwartet, beim DevKitC mit SDA 21 und SCL 22. Nur der native Test
`native_identity_alt` überschreibt die Startpins mit 16 und 17.

## Ziel ergänzen

1. Eine JSON-Datei unter `firmware/hardware-targets/` hinzufügen.
   Dateistamm und `id` müssen übereinstimmen. `processor` referenziert
   den Prozessor in [gpio_platforms.py](../firmware/scripts/gpio_platforms.py).
   `notExposed` enthält physisch vorhandene, nicht herausgeführte Pins.
   `reserved` gruppiert gesperrte Pins nach Funktion. `policy` ist die
   Überschrift der Freigabespalte der GPIO-Matrix.
2. In jedem zugehörigen Boardprofil die Ziel-ID als `hardwareTarget`
   eintragen. Das Profil muss genau einen I²C0 mit den Startpins enthalten.
   Der Generator prüft auch die Zuordnung vorab geladener Profile.
3. Den Header mit `--targets-only` neu erzeugen. Das Buildziel wählt den
   aus der ID abgeleiteten Schalter mit Präfix `ENVNODE_TARGET_`,
   Großbuchstaben und Unterstrichen anstelle von Bindestrichen.
4. Bei neuen Boardprofilen zusätzlich die regulären Profilartefakte erzeugen
   und die Änderungen überprüfen. Die GPIO- und NC-Berichte gruppieren
   mehrere Ziele getrennt. Bei nur einem Ziel bleibt das bisherige Format.

Die Zielreferenz ist eine interne Build- und Generatorangabe. Sie wird
weder in das öffentliche Profil-JSON noch in die EEPROM-PortMap aufgenommen.
Eine zusätzliche Kompatibilitätsprüfung bei OTA oder beim Lesen fremder
EEPROM-Daten ist B-Abschluss 3 vorbehalten.

## Prüfungen aus firmware

```sh
python3 -B scripts/generate_hardware_profiles.py --targets-only
python3 -B scripts/generate_hardware_profiles.py --gpio-matrix
python3 -B scripts/generate_hardware_profiles.py --gpio-nc-matrix
python3 -B scripts/generate_hardware_profiles.py --check-module-slots
python3 -B scripts/generate_hardware_profiles.py --check-gpio-nc
for t in test/tools/test*.py; do python3 -B "$t" || exit 1; done
for t in test/browser/*.cjs; do node "$t" || exit 1; done
pio test -e native -e native_identity_alt -e testboard_native
pio run -e esp32dev -e testboard
```

[Die Zieltests](../firmware/test/tools/test_hardware_targets.py) erzeugen
ein zweites Classic-Pinout ausschließlich aus Testdaten. Ein C++11-Hosttest
vergleicht alle 256 Pinwerte und die Startpins beider Ziele mit Python.
Ein separater Python-Test verarbeitet Classic- und synthetische S3-Daten
im selben Lauf. Fehlende, mehrdeutige oder unbekannte Ziele, ungeeignete Pins
und abweichende I²C0-Angaben werden abgewiesen. Die Testziele sind kein
Bestandteil der produktiven Zieldefinitionen.

## Regression

Vor und nach der Umstellung bestanden 817 von 817 nativen Testausführungen
einschließlich beider I²C0-Belegungen, sechs Browser-Skripte, 13 Plattformtests,
vier Exporttests, die SCT-Timer- und DMA-Tests und die PCNT-Prüfung.
Die Profiltests stiegen von 31 auf 32. Sechs Hardwarezieltests kamen hinzu.
Auch die lokale B45-Prüfung mit abgeschalteten Treibern und simuliertem
Konfigurationsspeicher bestand.

Die 89 früheren Ausgaben entsprechen weiterhin den SHA-256-Werten aus B15.
Als 90. Ausgabe wird der Zielheader separat gegen den Generator geprüft.
Die fünf bekannten Abweichungen zwischen Generatorinhalt und den vorhandenen
Dateien unter `docs/site/assets/testboard/v1` bestehen fort. Die vollständige
Option `--check` meldet deshalb weiterhin veraltete Tester-v1-Dateien.
Die beiden Classic-Matrizen, GPIO-Freigaben, SCT-Routen und 1026 PCNT-Ereignisse
sind bytegleich mit der Baseline. Slot- und NC-Prüfungen bestanden für alle
neun Profile, der SDK-Abgleich für alle 38 ADC-Zuordnungen.

## Speichervergleich in Byte

Die Baseline verwendet die Kennung `+687.g9967083`. Vor dem Umbau wurde
für die Kontrollmessung nur ein Test zur I²C0-Belegung ergänzt.
Kontroll- und Abschlussbuild tragen jeweils `+687.g9967083.dirty`.
Alle sechs Classic-Builds waren erfolgreich.

| Ziel | Messwert | Baseline | Kontrolle | Abschluss | Δ zur Kontrolle |
|---|---|---:|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 106288 | 0 |
| | Flash | 1684489 | 1684489 | 1684489 | 0 |
| | OTA-Datei | 1691088 | 1691088 | 1691088 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 82112 | 0 |
| | Flash | 1452289 | 1452305 | 1452305 | 0 |
| | OTA-Datei | 1458880 | 1458896 | 1458896 | 0 |

Die 16 zusätzlichen Byte beim Tester traten bereits im Kontrollbuild auf.
Die beiden lokalen OTA-Exporte entsprechen byteweise ihren Abschlussimages.
Vor und nach dem Umbau wies die Hostprobe bei beiden Images alle 65535
abweichenden Chip-IDs ab. Keine Laufzeit-Heapmessung oder Hardwareprüfung.
Kein S3-Build, kein Flashen und kein Release.
