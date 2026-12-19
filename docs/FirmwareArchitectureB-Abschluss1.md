<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B-Abschluss 1 – Prozessorpakete

Ausgangspunkt ist B45 (`94f0251`). Die Änderung kapselt die C++-Daten
und Treiber für GPIO, ADC und PCNT. Sie führt kein neues Buildziel ein.

## Aufbau und Erweiterung

[ProcessorPlatform.h](../firmware/lib/EnvNodePlatform/include/ProcessorPlatform.h)
ordnet die SDK- und Hostauswahl einem Verzeichnis im Include-Pfad von
EnvNodePlatform zu. Die öffentlichen Header laden daraus die jeweils
benötigte Definition. Der Build benötigt genau eine gültige Auswahl.
Anwendung und Sensorverwaltung behalten ihre bisherigen Schnittstellen.

| Paketdatei | Aufgabe | Classic | ESP32-S3 |
|---|---|---|---|
| Gpio.h | Physische Ein- und Ausgänge, Pull-ups und ADC1-Maske | vorhanden | vorhanden |
| AdcChannels.h | Physische ADC-Einheiten und Kanäle | 18 Routen | 20 Routen |
| Drivers.h | Verfügbare Implementierungen | alle vier | alle vier aus |
| SctChannels.h | SCT-Routen in stabiler Kontextreihenfolge | 34, 35, 36, 39 | offen |
| AdcCalibration.h und AdcTimer.h | Referenz, Konfiguration und Rohwertzugriff | vorhanden | offen |
| AdcDmaControl.h und AdcDmaFormat.h | DMA-Steuerung und Dekodierung | vorhanden | offen |
| PulseCounter.h | PCNT für den Regendetektor | vorhanden | offen |

Für einen weiteren Prozessor sind innerhalb dieser C++-Schicht drei Schritte nötig.

1. Ein Verzeichnis neben [esp32](../firmware/lib/EnvNodePlatform/include/esp32)
   und [esp32s3](../firmware/lib/EnvNodePlatform/include/esp32s3) mit den
   drei verpflichtenden Dateien der Tabelle anlegen.
2. Treiber in Drivers.h ausdrücklich als verfügbar oder fehlend kennzeichnen.
   Für aktivierte Treiber die zugehörigen Header bereitstellen. SCT benötigt
   Kalibrierung und eine Kanalliste, DMA zusätzlich das passende Datenformat.
3. Prozessor im zentralen Selektor registrieren und mit Hosttests prüfen.

Die gemeinsame Messlogik für SCT, das Zeitfenster und die Fehlerbehandlung
bleiben bestehen. Der Timer nutzt weiterhin ESP-Timer und FreeRTOS.
Die Trennung setzt die bisherigen Framework-Schnittstellen voraus.
Pinreservierungen, I²C0-Startbelegung, Python-Profilgenerator,
SCT-Portfreigaben im Boardprofil und OTA-Kompatibilität gehören zu den
folgenden Paketen.

## Erweiterungsprobe

[test_processor_platform.py](../firmware/test/tools/test_processor_platform.py)
kopiert nur die öffentlichen Header in ein temporäres Verzeichnis. Die Probe
ergänzt dort die native Auswahl um ein synthetisches Paket mit GPIO51,
ADC1-Kanal 7 und einer eigenen Kalibrierungsfunktion. Sie prüft die
GPIO-Abfragen, die SCT-Kanalauflösung, die Auswahl der Timer-Betriebsart
und das Fehlen von PCNT. Eine unvollständige Treiberliste muss beim
Übersetzen scheitern. Die Probe verwendet keine produktiven Prozessordaten
und führt keinen echten Timer aus.

## Wiederholung aus firmware

```sh
for t in test/tools/test*.py; do python3 -B "$t" || exit 1; done
for t in test/browser/*.cjs; do node "$t" || exit 1; done
python3 -B scripts/generate_hardware_profiles.py --check-module-slots
python3 -B scripts/generate_hardware_profiles.py --check-gpio-nc
pio test -e native -e native_identity_alt -e testboard_native
pio run -e esp32dev -e testboard
```

## Regression

Vor und nach dem Umbau bestanden alle 817 nativen Testausführungen,
sechs Browser-Skripte, 31 Python-Profiltests, vier Exporttests, die
SCT-Timer- und DMA-Tests und die PCNT-Prüfung. Die Zahl der
Plattformtests stieg von zwölf auf dreizehn. Der zusätzliche lokale
B45-Test mit deaktivierten Treibern und simuliertem Konfigurationsspeicher
bestand auch nach der Umstellung.

Der C++/Python-Vergleich deckt alle 256 Pinwerte je Prozessor ab.
Die 38 ADC-Zuordnungen stimmen mit den lokalen SDK-Tabellen überein.
Beide GPIO-Matrizen, Classic-Freigaben, SCT-Kontextindizes und 1026
PCNT-Ereignisse sind bytegleich mit der Baseline. Slot- und NC-Prüfungen
bestanden für neun Profile. Alle 89 Generatorausgaben entsprechen B15.
Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1`
bestehen fort.

## Speichervergleich in Byte

Die Baseline verwendet die Kennung `+686.g94f0251`. Für die Kontrollmessung
wurde vor dem Firmwareumbau nur der Hosttest zur Timer-Auswahl ergänzt.
Damit tragen Kontroll- und Abschlussbuild die gleiche Kennung
`+686.g94f0251.dirty`. Alle sechs Classic-Builds waren erfolgreich.

| Ziel | Messwert | Baseline | Kontrolle | Abschluss | Δ zur Kontrolle |
|---|---|---:|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 106288 | 0 |
| | Flash | 1684489 | 1684489 | 1684489 | 0 |
| | OTA-Datei | 1691088 | 1691088 | 1691088 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 82112 | 0 |
| | Flash | 1452289 | 1452305 | 1452305 | 0 |
| | OTA-Datei | 1458880 | 1458896 | 1458896 | 0 |

Die zusätzlichen 16 Byte beim Tester waren bereits vor dem Firmwareumbau
messbar. Gegenüber dem Kontrollbuild ergibt sich kein Größenunterschied.
Die lokalen OTA-Exporte stimmen mit den jeweiligen Abschlussimages byteweise
überein. Vor und nach dem Umbau wies die Hostprobe bei beiden Images alle
65535 abweichenden Chip-IDs ab.

Keine Laufzeit-Heapmessung oder Hardwareprüfung. Kein S3-Build,
kein Flashen und kein Release.
