<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B42–B45 – Verhalten bei fehlenden Sensortreibern

Ausgangspunkt ist B41 (`4768241`). Die Registrierung einer Sensorart und
ihre gespeicherte Kennung bleiben unabhängig von der Treiberverfügbarkeit.
Die Änderungen betreffen SCT013 und die Frequenzmessung des Regendetektors.
Regenwippe und externer ADS1115 behalten ihre eigenen Treiber.

## B42 – Verfügbarkeit

[SensorDriverAvailability.h](../firmware/include/SensorDriverAvailability.h)
verknüpft die Sensorarten mit der Treiberauswahl. Die Hostprüfungen decken
beide Prozessormodelle jeweils mit und ohne DMA-Anforderung ab.

| Modell | SCT mit DMA-Anforderung | SCT ohne DMA-Anforderung | Regenfrequenz |
|---|---|---|---|
| Classic | DMA | Timer | PCNT |
| ESP32-S3 | aus | aus | aus |

## B43 – SCT-Betriebsart

[AcquisitionModeSelection.h](../firmware/lib/EnvNodePlatform/include/AcquisitionModeSelection.h)
entscheidet vor dem Einbinden der Hardware-Header über den Messpfad.
Bei fehlender Kalibrierung oder fehlendem angefordertem Treiber bleibt
SCT aus. Die OTA-Pause und DMA-Diagnosen folgen der tatsächlichen Betriebsart.
Die Hosttests prüfen auch einen Classic mit fehlendem DMA-Treiber und
vorhandenem Timer. Es erfolgt kein automatischer Wechsel zum Timer.
Die Tests der Timer-Kalibrierung, DMA-Dekodierung, Fehlerbehandlung und
OTA-Pause bestanden.

## B44 – Sensoraufbau

[SensorFactory.cpp](../firmware/src/SensorFactory.cpp) meldet bei aktivem
Slot ohne Treiber vor der Speicherreservierung `DriverUnavailable` und
protokolliert Slotnummer und Implementierungskennung. Die betroffenen
Instanzen entfallen auch aus dem Speicherlayout der Factory.
[SensorRuntime.cpp](../firmware/src/SensorRuntime.cpp) überspringt diesen
Slot beim Start und beim Neuaufbau. Andere Konstruktionsfehler behalten
ihre bisherige Fehlerbehandlung. Eine C++11-Hostprobe prüfte die Syntax
beider Dateien mit deaktivierten Treibern und simulierten Bibliotheks-Headern.

## B45 – Konfiguration und Diagnose

- Beim Start bleibt ein ansonsten gültiger gespeicherter Stand erhalten.
  Die bisherige Prüfung von Profil, Pinbelegung und Ressourcen gilt weiter.
- Beim Speichern wird der bearbeitete Slot geprüft. Eine Aktivierung ohne
  passenden Treiber scheitert vor dem Schreiben. Abschalten bleibt möglich,
  soweit die bestehenden Abhängigkeitsprüfungen dies zulassen.
- Backup-Vorschau und Wiederherstellung weisen aktive Slots ohne Treiber ab.
  Deaktivierte Slots dürfen im Backup bleiben.
- Das Webformular blendet nicht unterstützte Varianten bei der Neuauswahl
  aus. Eine vorhandene Auswahl bleibt mit einem übersetzten Hinweis sichtbar.

## Prüfungen aus dem Verzeichnis firmware

```sh
for t in test/tools/test*.py; do python3 -B "$t" || exit 1; done
for t in test/browser/*.cjs; do node "$t" || exit 1; done
python3 -B scripts/generate_hardware_profiles.py --check-module-slots
python3 -B scripts/generate_hardware_profiles.py --check-gpio-nc
pio test -e native -e native_identity_alt -e testboard_native
pio run -e esp32dev -e testboard
```

## Ergebnisse und Stand der S3-Vorbereitung

Vor und nach B42–B45 bestanden 817 von 817 nativen Testausführungen,
sechs Browser-Skripte, 31 Profiltests, vier Exporttests und die SCT- und
PCNT-Hosttests. Die Plattformtests stiegen von neun auf zwölf. Beide
GPIO-Matrizen, DevKitC-Freigaben, SCT-Routen und 1026 PCNT-Ereignisse
blieben bytegleich. Die Slot- und NC-Prüfungen bestanden für neun Profile.
Alle 89 Generatorausgaben entsprechen B15. Die fünf bekannten Abweichungen
unter `docs/site/assets/testboard/v1` bestehen fort.

Eine zusätzliche lokale Hostprobe verwendete den echten ConfigurationService
mit simuliertem Speicher, Classic-Pins und abgeschalteten SCT- und PCNT-Treibern.
Sie prüfte den Neustart aus einem Snapshot mit GPIO35 und GPIO17, den
SCT-Kalibrierwert 1,48, das Ändern eines unabhängigen SolarPosition-Slots,
das Ablehnen der Aktivierung und des Imports sowie die erfolgreiche
Importvalidierung nach dem Deaktivieren beider Slots. Diese separate Probe
ist im Umfang der 817 nativen Testausführungen nicht enthalten.

Für Sense Uno S3 fehlen noch die Reservierungen des konkreten Ziels,
die I²C0-Belegung vor dem Lesen des Board-EEPROMs, die Profilintegration
und das eigene Build- und OTA-Ziel. Die Treiber für SCT und PCNT bleiben
offen. Der erste S3-Build und die physische Abnahme stehen aus.

## Speichervergleich in Byte

Beide Classic-Builds bestanden in beiden Läufen. Die abschließenden lokalen
OTA-Dateien sind bytegleich mit den jeweiligen PlatformIO-Images.
Die Hostprobe wies vor und nach dem Umbau bei beiden Images alle 65535
abweichenden Chip-IDs ab.

| Ziel | Messwert | Baseline B41 | B45 | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1684321 | 1684489 | +168 |
| | OTA-Datei | 1690912 | 1691088 | +176 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1452193 | 1452305 | +112 |
| | OTA-Datei | 1458784 | 1458896 | +112 |

Der gemeinsame Webtextkatalog enthält eine neue Meldung. Die Build-Kennung
änderte sich von `+685.g4768241` auf `+685.g4768241.dirty`. Die jeweiligen
Anteile am Größenunterschied wurden nicht getrennt gemessen.
Keine Laufzeit-Heapmessung oder Hardwareprüfung. Kein S3-Build,
kein Flashen und kein Release.
