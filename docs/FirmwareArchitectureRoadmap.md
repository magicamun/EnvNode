<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# Roadmap und Merge-Strategie für Classic, ESP32-S3 und Remote

**Stand nach `b6667f6` – Pause bis zur Ankunft von Board und DevKit.**
Der nächste Schritt ist die elektrische Prüfung des S3-Prüfadapters.

Classic und ESP32-S3 sollen dieselbe Firmwarebasis nutzen. Damit erreichen
Fehlerkorrekturen an gemeinsamen Funktionen nach dem Merge beide Plattformen.
Das erste S3-Ziel ist das ESP32-S3-DevKit auf dem Sense Uno S3.
Flex Duo S3 bleibt zurückgestellt. S3 Zero ist aktuell kein Ziel.

## Ausgangslage

Phase B ist abgeschlossen. Beide Classic-Builds und 823 native Tests waren
erfolgreich. Auf Weather 0.4 gelang der Wechsel zur Architektur-Firmware
einschließlich Neuprovisionierung. Der Regendetektor liefert weiterhin Werte.
Die vollständige Classic-Abnahme und der erste S3-Firmwarebuild stehen aus.

Die bisherigen Ergebnisse sind in [B-Abschluss 3](FirmwareArchitectureB-Abschluss3.md),
[EEPROM-Migration und Rückweg](FirmwareArchitectureB-Abschluss3.1.md) und
[Profilauswahl bei Onlinezugriff](FirmwareArchitectureB-Abschluss3.2.md) dokumentiert.

## Reihenfolge nach der Pause

| Schritt | Aufgabe | Prüfergebnis |
|---|---|---|
| 1 | [S3-DevKit-Prüfadapter](../firmware/testboard/fixture-esp32-s3-devkitc0.1.json) aufbauen und elektrisch prüfen | Versorgung und Pinzuordnung stimmen mit Schaltplan und Adapterdefinition überein. |
| 2 | Sense Uno, Flex Duo und Sense Uno S3 aufbauen | Bestückung, Revision und Versorgung jedes Boards sind geprüft. |
| 3 | Tester-Firmware für Sense Uno S3 anpassen | Der Tester kann den externen Prüfling über den Adapter ansprechen und die vorgesehenen Prüfungen ausführen. |
| 4 | Board- und Prüfprofile mit der Hardware abgleichen | Sense Uno 0.5 und Flex Duo 0.11 haben bereits Profile. Für Sense Uno S3 sind Hardwareziel, Pinout, I²C0, Boardprofil und Prüfprofil festgelegt und geprüft. |
| 5 | Sense Uno und Flex Duo mit Classic testen und provisionieren | Prüfergebnisse, EEPROM-Rücklesen und Normalbetrieb nach Neustart sind für beide Boards nachgewiesen. |
| 6 | Sense Uno S3 mit dem Tester prüfen und extern provisionieren | Der Tester liest das geschriebene Profil, die Zielkennung und die Identitätsdaten korrekt zurück. |
| 7 | Erstes S3-Firmwareziel einrichten, bauen und auf Sense Uno S3 testen | PlatformIO-Konfiguration, Partitionierung und OTA-Export sind geprüft. Boot, Profilwahl, Netzwerk und Webverwaltung funktionieren auf dem Board. |
| 8 | Fehlende S3-Treiber ergänzen und funktionale Gleichheit prüfen | Die vorgesehenen Messfunktionen einschließlich SCT und Regenmessung sind im Vergleich mit Classic abgenommen. |

Beim ersten S3-Build dürfen noch fehlende Treiber kontrolliert deaktiviert
bleiben. Ein erfolgreicher Erststart allein reicht für den Merge nicht aus.

## Merge zurück nach main

### Funktionale Änderung separat übernehmen

Der Commit `d2d1133` ergänzt konfigurierbare Schrittweiten für beide
Hysterese-Schwellwerte im Webeditor und in MQTT Discovery einschließlich
Speicherung und Backup. Die Funktion ist unabhängig vom Plattformumbau.
Auf dem Feature-Branch bestanden 133 native Tests und der ESP32-Build.
Der RainControl-Praxistest bestätigte 25 L für beide Schwellwerte.

- [ ] Vor dem Abgleich mit `main` einen eigenen Funktionsbranch vom aktuellen
  `main` abzweigen und `d2d1133` mit `git cherry-pick -x d2d1133` übernehmen.
- [ ] Build, Controller-, Discovery- und Backup-Tests auf diesem Stand prüfen.
  Die Funktion separat in `main` integrieren und den Zielcommit hier vermerken.
- [ ] Beim anschließenden Architekturmerge prüfen, dass der Diff gegenüber
  `main` die Schrittweitenfunktion bereits voraussetzt. Im Merge-Bericht
  auf den separaten Funktionscommit verweisen.

### Architektur abnehmen und zusammenführen

Die Integration bleibt bis zur Abnahme auf `feature/firmware-architecture`.
Vor dem Rückmerge die zwischenzeitlichen Änderungen aus `main` in den
Feature-Branch integrieren. Insbesondere die parallel gepflegten Tester-,
Hardware- und Profiländerungen abgleichen. Am zusammengeführten Stand
folgende Punkte prüfen und die Ergebnisse dokumentieren.

- [ ] Classic und Sense Uno S3 bestehen die Hardwareabnahme für die jeweils vorgesehenen Funktionen. Gemeinsame Mess-, Netzwerk-, MQTT- und Webfunktionen verhalten sich gleich.
- [ ] Tester, Provisionierung und OTA funktionieren für die vorgesehenen Ziele. Unpassende Firmware und PortMaps werden abgewiesen.
- [ ] Erstprovisionierung, Migration, UUID-Erhalt und Rückweg sind geprüft. Bekannte Grenzen älterer Firmware und des Online-Katalogs sind dokumentiert.
- [ ] Alle betroffenen Builds und Regressionstests bestehen. Flash, OTA-Reserve, statisches RAM und freier Heap im Betrieb sind bewertet.

Nach erfolgreicher Abnahme `feature/firmware-architecture` in `main` mergen.
Anschließend Classic und S3 gemeinsam auf `main` weiterentwickeln und
gemeinsame Änderungen auf beiden Plattformen prüfen.

## Remote als eigene Entwicklungsphase

Erst nach dem Merge `feature/remote` vom konsolidierten `main` abzweigen.
Kommunikationswege, Energie- und Schlafmanagement, autonomer Betrieb,
Messwertpufferung, Synchronisation und die Rollen von Basisstation und
Remote-Sensor gehören in diese Phase. Die konkrete Ausgestaltung bleibt offen.
