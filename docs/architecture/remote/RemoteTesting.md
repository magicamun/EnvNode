# Ressourcen und Abnahme · R0.8, R0.21–22

[Architektur](RemoteArchitecture.md) · [Entwicklungsfolge](RemoteRoadmap.md)

## Zielbudgets

| Ressource | Entwicklungsziel |
| --- | --- |
| Gateway | 16 reguläre Nodes, 32 im Belastungstest |
| Je Node | 4 physische Sensoren, 16 Messgrößen |
| Gemeinsamer Remote-Pool | 128 aktive Messgrößen, unabhängig von 16 lokalen Sensorplätzen |
| STM32U073CBT | Anwendung bis 96 KiB Flash und 30 KiB RAM einschließlich Stack bei 128/40 KiB vorhanden |
| EEPROM | 4 KiB, versionierte Datensätze, keine Schreiboperation pro Messung |
| Funk | regulär möglichst bis 64 Byte, effektive Kapazität abhängig vom Funkprofil |
| Energie | mindestens zwölf Monate im dokumentierten Referenzbetrieb |

Die Maxima sind nicht gleichzeitig pro Teilnehmer verfügbar. 32 Nodes mit je einem BME280 belegen 96 Messgrößen. Für 32 × 16 reicht der Pool nicht. Vor Aktivierung zusätzlich Sendezeit und Gateway-Antwortlast prüfen. Buildgrößen, Stackspitzen, Tabellenbedarf und größten freien Speicherblock auf dem Ziel messen.

## Abnahmematrix

Keine Stufe ist allein durch dieses Dokument bestanden. Pro Test Build, Hardwarestand, Konfiguration, erwartetes und beobachtetes Ergebnis, Messdatei und Abweichungen protokollieren.

| Stufe | Prüfung | Erwartung |
| --- | --- | --- |
| A1 | Native Tests mit virtueller Zeit, reproduzierbarer Funkstrecke und simulierter Persistenz | Kern ohne MCU-Zugriff ausführbar, wiederholbare Ergebnisse |
| A2 | Ein Classic-Knoten am S3 | Pairing, Messwerte, Änderung und bestätigter Wiederanlauf |
| A3 | Mehrere reale Knoten | Quellen getrennt, Ausfall eines Geräts bleibt lokal begrenzt |
| A4 | 16 simulierte Nodes | Regulärer Betrieb mit Controller, Display, Web und MQTT |
| A5 | 32 simulierte Nodes, Pool bis 128 und darüber | Vollständige Aufnahme oder begründete Ablehnung, Altbestand intakt |
| A6 | 30 virtuelle Tage, Timerüberlauf zusätzlich erzwingen | Keine Frischefehler, unbeschränkten Warteschlangen oder dauerhaften Wiederholungsschleifen |
| A7 | Mindestens sieben reale Tage | Datenalter, Paketverluste, Speicher und Neustarts ausgewertet |
| A8 | STM32 mit identischen Protokollfällen | Funktionsparität und gemessene Ressourcen innerhalb des Budgets |
| A9 | Vollständige Batteriezyklen zwischen zwei Aufwachvorgängen messen | Hochrechnung mit Reserve im festgelegten Referenzprofil erfüllt Laufzeitziel |

## Pflichtfälle

- Abbruch während Pairing, Persistenz und Konfigurationswechsel. Altes ACK, verlorenes ACK und Neustart beider Seiten. Nur vollständige gültige Konfiguration aktiv.
- Verzögerung, Kollision, Doppelsendung, fremde oder manipulierte Nachricht, Wiederholung nach Batteriewechsel und erschöpftes Funkbudget. Keine unzulässige Zustandsänderung.
- Einzelner Sensorausfall bei erreichbarem Node, veralteter Eingang einer Berechnung und unterschiedliches Controller-Maximalalter. Fehlerstrategie und Wiederherstellung beobachten.
- Gerätetausch mit kompatiblen und inkompatiblen Quellen. Logische IDs bleiben stabil, keine doppelten HA-Entitäten. Ausfall des Gateways sperrt alle abhängigen Quellen.
- USB-Wechsel, Unterspannung, Deep Sleep und DFU mit anschließender Wiederherstellung. Batteriepfad auf Rückspeisung prüfen.

Die leichte Gateway-Simulation stellt virtuelle Geräte über dieselben fachlichen Schnittstellen bereit. Die native Simulation kontrolliert zusätzlich Zeit, Funk und Fehler. Keine Simulation ersetzt Funk-, Strom- oder mechanische Messungen.
