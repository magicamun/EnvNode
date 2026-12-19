<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B-Abschluss 3.1 – Fertigungsdaten bei der Neuprovisionierung

Ausgangspunkt ist `983b306` auf `feature/firmware-architecture`. Dieser Stand
ergänzt [B-Abschluss 3](FirmwareArchitectureB-Abschluss3.md) um den Lesezugriff
auf ältere PortMaps für die Provisionierung von EnvNode und Tester.

## Wechsel von main zur Architektur-Firmware

1. Vor dem Wechsel Konfiguration exportieren und Profil, Revision, Seriennummer,
   Charge, Fertigungsdatum und UUID für den Rückweg festhalten.
2. Nach dem Wechsel in der Hardwareverwaltung unter `/hardware` die
   ausgelesenen Daten prüfen und das passende Boardprofil samt Revision wählen.
3. **Vorhandene Fertigungsdaten übernehmen** kopiert Seriennummer, Charge und
   Fertigungsdatum in das Formular. Die UUID ist schreibgeschützt. Die
   Provisionierung verwendet den vorhandenen gültigen UUID-Datensatz weiter.
4. Angaben vergleichen, Schreiben ausdrücklich bestätigen und nach erfolgreicher
   Prüfung neu starten. Die Firmware schreibt eine neue v3 aus dem gewählten
   Profil. Die alte Pinbelegung wird nicht übernommen.

| EEPROM-Befund | Angezeigte Daten | Normalbetrieb mit dieser PortMap |
|---|---|---|
| v1 | Profil, Revision, Seriennummer, vorhandene UUID. Charge und Datum gab es in v1 noch nicht. | Nein |
| v2 | Wie v1 sowie vorhandene Charge und Fertigungsdatum | Nein |
| v3 | Wie v2 | Nur nach den bisherigen Ziel- und Laufzeitprüfungen |

Die UUID liegt getrennt bei 0x20. Wenn sie noch fehlt, erstellt der
Provisionierungsdienst sie beim bestätigten Schreiben. Eine beschädigte UUID
wird nicht automatisch ersetzt. Die Home-Assistant-Kennung basiert weiterhin
auf der eFuse-MAC des ESP32.

## Rückweg zu main

Der geprüfte ältere Stand `054989f` versteht v3 nicht. Vor dem Rückweg die
aktuellen Fertigungsdaten separat sichern. Die ältere Firmware ohne
Hardwarezielkennung per USB einspielen. Das externe Board-EEPROM mit dem
Tester aus diesem alten Stand, dem passenden eingebauten Profil und den
gesicherten Werten neu provisionieren. Das EEPROM dabei nicht löschen.
Der alte Tester kann v3 als beschädigt anzeigen. Bei einem anderen Fehlerbild
vor dem Schreiben die Identität des angeschlossenen Boards prüfen.

## Technische Grenzen und Nachweis

Nur der [EEPROM-Leser](../firmware/lib/EnvNodeIdentity/src/BoardPortMapStore.cpp)
darf die alten CBOR-Formate dekodieren. Die Bankauswahl und CRC-Prüfung
bleiben bestehen. Felder, Länge und vollständiger Verbrauch des Datensatzes
werden geprüft. Profil-ID, Revision und Seriennummer müssen zur ENID passen.
Bei ungültigen oder widersprüchlichen Daten bietet der Dialog keine Übernahme an.
Der öffentliche Profildecoder und der Schreiber bleiben auf v3 beschränkt.

- Die [Migrationstests](../firmware/test/test_board_port_map/test_main.cpp)
  verwenden eine [Weather-0.4-PortMap](../firmware/test/support/LegacyWeatherMap.h)
  aus `054989f`. Sie prüfen v1 und v2, die Sperre vor der Bestätigung, die
  UUID vor und nach dem Schreiben, fehlende und widersprüchliche Daten sowie
  den Neustart mit v3.
- Der Browser-Test prüft die Anzeige aller vier Identitäts- und Fertigungswerte,
  die ausdrückliche Übernahme der drei editierbaren Werte sowie die erneute
  Bestätigung nach einem Wechsel des Prüflings.
- Ein zusätzlicher Hostversuch mit beiden Versionen der Identitätsbibliothek
  simulierte den Weg v2 → v3 → v2 in einem 4096-Byte-EEPROM. Die ersten
  64 Byte einschließlich ENID und UUID blieben identisch. Die neue Firmware
  las Charge und Datum aus v2. Der alte Schreiber erhielt sie beim Rückweg
  erneut aus der separaten Sicherung. Kein physischer Gerätetest.

## Speichervergleich

Alle Werte in Byte. Die Baseline stammt vom sauberen Stand. Für die Kontrolle
wurde ausschließlich ein Browsertest erweitert. Kontrolle und Abschluss tragen
beide die Kennung `+689.g983b306.dirty`. Bereits die Kontrolle enthielt bei
beiden Produkten 16 Byte mehr Flash und BIN als die Baseline.

| Classic-Ziel | Messwert | Baseline | Kontrolle | Abschluss | Δ zur Kontrolle |
|---|---|---:|---:|---:|---:|
| EnvNode 0.10.0 | Statisches RAM | 106288 | 106288 | 106288 | 0 |
| | Flash | 1686633 | 1686649 | 1686893 | +244 |
| | OTA-BIN | 1693248 | 1693264 | 1693504 | +240 |
| Tester 0.21.0 | Statisches RAM | 82120 | 82120 | 82120 | 0 |
| | Flash | 1452989 | 1453005 | 1453269 | +264 |
| | OTA-BIN | 1459600 | 1459616 | 1459872 | +256 |

Die OTA-Partition von 1835008 Byte lässt 141504 Byte für EnvNode und
375136 Byte für Tester frei. Laufzeit-Heap und Stackreserve wurden nicht gemessen.

## Regression

- `pio test -e native -e native_identity_alt -e testboard_native` bestand
  zunächst mit 821/821, anschließend mit 823/823 Fällen. Der Tester lieferte
  über die Webroute die Fertigungsdaten der alten v2 ohne EEPROM-Änderung.
- Sechs Browser-Skripte, 58 Python-Unittests, Modulslots, GPIO- und NC-Matrizen,
  PCNT mit 1026 Ereignissen, SCT-DMA und Timer, ADC-Routen und Konfiguration
  ohne aktive Treiber bestanden. Die fünf bekannten Abweichungen des alten
  Tester-v1-Katalogs wurden wie in der Baseline ausgeklammert.
- `pio run -e esp32dev -e testboard` bestand bei allen drei Messungen.
  Beide exportierten BIN-Dateien stimmen mit den Abschlussimages überein.
  Die OTA-Kennungen wurden am Host in beiden Wechselrichtungen geprüft.

Kein S3-Firmwarebuild, kein Flashen und kein Release.
