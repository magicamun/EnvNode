# EnvNode Remote · Architektur R0

Stand 21.12.2026 · Fachlich abgestimmt für Generation 1. Diese Spezifikation beschreibt den Zielzustand. Die Implementierung beginnt erst nach gesondertem Startsignal. Ausgangsstände sind main 054989f und feature/firmware-architecture 2be273c.

**Verbindlich** bezeichnet Produktentscheidungen. **Ziel** bezeichnet zu messende Budgets und Abnahmewerte. **Vorschlag** und **offen** erfordern eine technische Entscheidung vor der jeweiligen Implementierung.

| Abschnitt | Entscheidung und Vertiefung |
| --- | --- |
| R0.1–3 | Geräte, Sensoren und Identitäten in [Hardware](RemoteHardware.md) und [Provisionierung](RemoteIdentityAndPairing.md) |
| R0.4–5 | [Datenmodell, Empfangsfenster und Soll/Ist-Abgleich](RemoteProtocol.md) |
| R0.6–8 | [Schutz](RemoteSecurity.md), [Fehlerverhalten](RemoteGatewayIntegration.md), [Budgets und Simulation](RemoteTesting.md) |
| R0.9–10 | [Profile und dynamische Sensorbestückung](RemoteHardware.md) |
| R0.11 | [Identity und Funk-Pairing](RemoteIdentityAndPairing.md) |
| R0.12–13 | [Quellen, Kapazitätsprüfung und Austausch](RemoteGatewayIntegration.md) |
| R0.14 | [Kommunikationsabläufe](RemoteProtocol.md) |
| R0.15 | [Plattformweite Messwertqualität](RemoteGatewayIntegration.md#messwertqualität) |
| R0.16–17 | [Energie und Batterie](RemotePowerManagement.md) |
| R0.18–19 | [Diagnose und Versionswechsel](RemoteProtocol.md#diagnose-und-kompatibilität) |
| R0.20 | [Sicherheitsarchitektur](RemoteSecurity.md) |
| R0.21–22 | [Ressourcen und Abnahme](RemoteTesting.md) |
| R0.23 | Plattformen und Komponenten unten, anschließend [Roadmap](RemoteRoadmap.md) |

## Plattformen und Komponenten

Ein dauerhaft empfangendes Gateway bedient autonome Sensorknoten in einer Sternstruktur. Der Knoten initiiert jede reguläre Kommunikation. LoRa Point-to-Point im 868-MHz-Bereich ist die Basis. Mesh, Repeater, Fernaktoren, autonome Controller auf dem Knoten und Funkupdates liegen außerhalb der ersten Generation.

| Ziel | Rolle | Grenze |
| --- | --- | --- |
| EnvNode auf ESP32-S3 | Gateway im regulären Build | Dienst bei gültigem Modulprofil, ausreichenden Ressourcen und aktivierter Konfiguration |
| EnvNode auf ESP32 Classic | Bestehende lokale Funktionen | Gateway, Funkprotokoll und Remote-Speicherpool beim Kompilieren ausschließen |
| Eigenständige Remote-Firmware auf ESP32 Classic | Referenzknoten auf Sense Uno Classic | Kein WLAN, Webserver, MQTT oder dauerhaft erhaltener RAM erforderlich |
| Dieselbe Remote-Anwendung auf STM32U073CBT | Batterieknoten | Eigene Plattformadapter, gleicher fachlicher Kern |
| Tester | Herstellung und Prüfung | Gemeinsame Identitätsformate und passende Prüfadapter |
| Native | Reproduzierbare Tests | Dieselben fachlichen Schnittstellen |

S3 als Remote bleibt optional. Flex Duo S3 ist keine Voraussetzung. Die gemeinsame Messwertqualität gilt auch auf Classic.

### Vorgeschlagene Bibliotheksgrenzen

| Komponente | Zuständigkeit |
| --- | --- |
| EnvNodeRadio | SX1262, SPI, Reset, BUSY und Interrupts über Plattformadapter |
| EnvNodeRemoteProtocol | Kodierung, Versionen, Nachrichtenprüfung und Einbindung geprüfter Kryptobibliotheken |
| Gemeinsamer Transport | Sendezeitbudget, Empfangsfenster, Prioritäten, Wiederholungen und Duplikate |
| EnvNodeRemoteCore | Zustandsautomat, Sensorbetrieb, Konfiguration, Schlafplanung |
| EnvNodeRemoteGateway | Zuordnungen, Pairing, Messwerte, Konfigurationsabgleich und Diagnose |

Vor neuen Schnittstellen vorhandene Treiber, MeasurementType, MeasurementValue, Profile und Resolver prüfen. Fachlicher Kern ohne Arduino-, Betriebssystem- oder MCU-Abhängigkeit. Plattformadapter kapseln Funkzugriff, Sensorbus, Zeit, Energie, Persistenz, Zufall und Diagnose. Keine dynamische Speicherallokation im regulären Messzyklus. Native, ESP32- und STM32-Builds früh gemeinsam prüfen. Die endgültigen Bibliotheksnamen und Build-Ziele sind offen.
