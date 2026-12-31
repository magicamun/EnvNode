# Entwicklungsfolge nach R0

[Architektur und Entscheidungen](RemoteArchitecture.md) · [Abnahmematrix](RemoteTesting.md)

**Startbedingung:** Erst Classic und Sense Uno S3 abnehmen, den Architekturstand mit main konsolidieren und den vereinbarten Rückmerge abschließen. Board- und Modulidentität, Persistenz, Validierung und Hardware-Provisionierung prüfen. Vor Implementierung Experimentalhardware und ausdrückliches Startsignal abwarten. Erst dann feature/remote vom konsolidierten main abzweigen. Flex Duo S3 bleibt zurückgestellt.

| Phase | Ergebnis und Übergang |
| --- | --- |
| R0 | Fachlicher Entwurf. Offene technische Entscheidungen unten verfolgen. |
| R1 | Native, Classic-Remote und STM32-Build einrichten, S3-Gateway und Classic-Ausschluss prüfen |
| R2 | Beide Funkmodule nach [Bring-up](../../bringup/SX1262-Remote-Rev0.3.md) elektrisch abnehmen |
| R3 | Gemeinsamer Treiber, Transport, bidirektionale Funkstrecke und simulierte Gegenstelle |
| R4 | Versioniertes Protokoll, Sicherheitsverfahren, Testvektoren, Funkbudget und Fehlerfälle |
| R5 | Classic-Remote mit Messzyklus, Sensorprofilen, Schlaf und Wiederanlauf |
| R6 | Provisionierung, Pairing, geschützte Bindung und Reset reproduzierbar prüfen |
| R7 | S3-Gateway, automatische Quellenaufnahme, Controller und MQTT/HA |
| R8 | Verwaltung, Profile, Soll/Ist-Abgleich, Diagnose und simulierte Nodes in der Weboberfläche |
| R9 | A1–A7 auswerten. Fachliche Architektur mit S3 und Classic abnehmen. |
| R10 | STM32-Plattformadapter und Zielhardware abnehmen, A8. Protokoll und Zustandsautomat beibehalten. |
| R11 | Energieoptimierung, Batteriemessung und A9 |
| R12 | Feldtest in Gewächshaus, Garten und Zisterne, Gehäuse, Fertigungsprüfung und Anwenderdokumentation |

## Offene Entscheidungen nach Fälligkeit

- Vor R1 die bestehenden Schnittstellen mit der [Gateway-Übergabe](RemoteGatewayIntegration.md) abgleichen. EEPROM-Belegung auf Classic, STM32-Toolchain und Treiberabhängigkeiten klären.
- Vor R3 regionales Funkprofil, Antenne, zulässige Sendeleistung und Messaufbau festlegen.
- Vor R4/R6 Vertrauensmodell, Bibliotheken, Schlüsselspeicher, Neustartsicherheit, Paketformat, Fenster und Grenzen für Wiederholungen entscheiden.
- Vor R7 stabile Quellenreferenzen, Migration, Fristen, MQTT-Adressierung und HA-Verfügbarkeit prüfen.
- Vor STM32-Layoutfreigabe Versorgung, Sensorbus, Carrier, DFU-Zugang und Batteriemessung klären. Vor R11 das Referenzprofil mit Sensoren, Intervallen, Funkparametern, Zelltyp und Temperaturbereich festlegen.
