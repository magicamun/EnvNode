# Kommunikation · R0.4–5, R0.14, R0.18–19

[Architektur](RemoteArchitecture.md) · [Sicherheit](RemoteSecurity.md)

## Messzyklus

Aufwachen → Sensoren versorgen → messen und validieren → Sendeentscheidung → ggf. übertragen → Empfangsfenster → Konfiguration prüfen und sichern → schlafen.

Der Node braucht keine Kalenderzeit. Lokaler Timer, zufälliger Startversatz und Jitter reduzieren wiederholte Überlappungen. Vorschlag für den Start: Messung und Versand alle 300 s, Sendejitter ±5 s. Bei unterschiedlichen Intervallen bleibt der Messtakt unabhängig. Das Gateway versieht Eingänge mit Empfangszeit. Bei älteren Messungen überträgt der Node das relative Alter.

Periodischer Versand bildet den Heartbeat. Optional löst eine Änderung gegenüber dem zuletzt gesendeten Wert eine frühere Übertragung aus. Beispiel: Messung alle 60 s, Versand spätestens nach 900 s, vorzeitig ab 1 °C oder 5 Prozentpunkten Feuchteänderung. Deaktivierte Schwellen ergeben periodischen Betrieb. Mindestabstand und zulässige Funklast haben Vorrang. Fachliche Grenzwerte, Alarmierung und Aktorentscheidungen liegen im Gateway.

## Zustellung

| Nachrichtengruppe | Verhalten |
| --- | --- |
| JOIN, IDENTITY, CAPABILITIES | Bestätigter Austausch bei Einrichtung und relevanten Änderungen |
| MEASUREMENT | Vollständiger aktueller Satz einschließlich Gültigkeit. Keine reguläre Empfangsbestätigung. |
| STATUS, ERROR | Kompakte Diagnose. Priorität und begrenzte Wiederholungen für kritische Ereignisse noch festlegen. |
| CONFIG | Gateway sendet vorbereiteten Sollstand im Empfangsfenster nach Uplink |
| CONFIG_ACK | Version und Ergebnis. Keine Bestätigung einer Bestätigung. |

Gateway speichert Soll- und bestätigten Iststand separat. Node validiert vollständig, speichert ausfallsicher, aktiviert und bestätigt. Bei Fehler bleibt der alte Stand gültig. Ein späterer authentifizierter Versionsbericht kann ein verlorenes ACK ersetzen. Doppelte Aufträge sind idempotent. Alte Pakete anhand der zugehörigen Konfigurationsversion dekodieren oder kontrolliert verwerfen. Ein fehlendes Gateway löst keine Endlosschleife aus.

Antworten vorab bereitstellen. Web und MQTT dürfen das Funkfenster nicht blockieren. Beginn, Dauer und Verlängerung bei erkanntem Paketanfang anhand realer Laufzeiten dimensionieren. Pro Sender und relevantem Teilband Sendezeit einschließlich Wiederholungen berücksichtigen. Gateway-Antworten konkurrieren um dasselbe Budget. Zulässiges Funkprofil vor Funkbetrieb am Einsatzort prüfen.

## Datenformat – Vorschlag

Binär, versioniert, mit Nachrichtentyp, Flags, Netzwerk- und Node-Adresse, Sequenz, Konfigurationsstand, Nutzdaten und Authentifizierung. Beispiele für Skalierung: Temperatur in 0,01 °C, Feuchte in 0,01 Prozentpunkten, Druck in Pa, Batteriespannung in mV. Gültigkeit separat signalisieren. Bestätigtes Profil definiert die Zuordnung.

Ziel bis 64 Byte für reguläre Telegramme. 16 Messgrößen passen nicht in jedem Fall hinein. Vor Festlegung Größen einschließlich Alter und Schutz berechnen. Bei Aufteilung Satzkennung, Vollständigkeit, Ablauf und Verhalten bei Teilverlust festlegen. Keine stillschweigende Kürzung. Feldbreiten, Byte-Reihenfolge, Fehlercodes und Sicherheitsformat sind offen.

## Diagnose und Kompatibilität

Kompakter Status etwa täglich und bei relevanten Änderungen. Versorgung, Spannung vor und unter Last, Neustartursache, Fehler und Wiederholungen bedarfsgerecht melden. RSSI, SNR, letzter Empfang und geschätzte Paketverluste entstehen am Gateway. Ausführliche Diagnose lokal per USB.

Firmware-, Protokoll- und Konfigurationsversion getrennt behandeln. Gateway-Ziel ist Unterstützung der aktuellen und vorherigen Protokollhauptversion. Unbekannte Pflichtfunktionen kontrolliert ablehnen. Beim STM32 lokales USB-DFU, kein Funkupdate in Generation 1. Identität und kompatible Bindung erhalten. Bei inkompatiblen Sicherheitszuständen gesicherte Neueinrichtung verlangen.
