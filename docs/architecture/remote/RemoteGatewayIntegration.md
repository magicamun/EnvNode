# Gateway, Messwertquellen und Qualität · R0.7, R0.12–15

[Architektur](RemoteArchitecture.md) · [Sensoridentität nach ADR-0010](../../adr/0010-sensor-identity.md)

## Übergabe an die Firmwarearchitektur

Plattformweit gelten getrennte Aufgaben für Quellenbeschreibung, Messwertzugriff und Verbraucher. Die Qualitätsregeln gelten bereits für lokale, simulierte und berechnete Quellen. Remote-Verwaltung und deren Speicherbedarf bleiben auf den S3-Gateway-Build begrenzt.

| Beobachtung in feature/firmware-architecture 2be273c | Konsequenz für den Entwurf |
| --- | --- |
| MeasurementSourceReference enthält SensorId und MeasurementType. IMeasurementResolver bietet latest an. | Bestehende Referenzen lesbar halten. Stabile logische IDs unabhängig von Funkadresse und Steckplatz abbilden. |
| MeasurementSnapshotCache indiziert über Slot und Typ und lehnt IDs über 16 ab. | Lokalen Speicher beibehalten, Remote-Pool getrennt dimensionieren, gemeinsamen Zugriff ermöglichen. |
| MeasurementSnapshot führt acceptedMonotonicMs und revision. | Empfangszeit, Alter bei Empfang und letzten gültigen Wert unterscheiden. Revision bleibt Änderungskennung. |
| PropertyResolver sucht ISensor über SensorManager. | Auch Auflistung und Beschreibung müssen Quellen ohne lokalen Treiber finden. |
| ControllerWebSupport, ControllerFactory und ControllerRuntime prüfen lokale Slotgrenzen. | Auswahl, Speichern, Wiederladen und Laufzeit gegen dieselbe Quellenbeschreibung validieren. |
| HomeAssistantDiscoveryPublisher nutzt Masken pro lokalem Sensor. | Discovery und Entfernung je logischem Gerät verwalten. Keine Vergrößerung aller Classic-Arrays. |

Offen ist die Wahl zwischen persistenter ID-Abbildung und erweiterter Referenz. Keine numerischen ID-Bereiche vor der Migrationsprüfung festschreiben.

## Vollständige Aufnahme

Alle aktivierten Messgrößen erscheinen automatisch in der gemeinsamen Quellenauswahl. Keine manuelle Übernahme und kein Verbrauch der 16 lokalen Sensorplätze. Bei Pairing oder Erweiterung zuerst alle benötigten Plätze, Typen und Abhängigkeiten prüfen. Platz für die Änderung reservieren und erst nach Bestätigung umschalten. Bei Ablehnung bleiben bisherige Konfiguration und Referenzen aktiv. Der Anwender sieht den fehlenden Ressourcenbedarf.

Beispiel: Bei 127 von 128 belegten Remote-Messgrößen wird ein zusätzlicher SHT40 mit zwei Größen vollständig abgelehnt. Beim Austausch SHT40 gegen BME280 bleiben kompatible Temperatur- und Feuchtequellen erhalten. Nur der zusätzliche Druckwert benötigt einen neuen Platz. Vor Löschen verwendeter Quellen müssen Abhängigkeiten aufgelöst oder neu zugeordnet werden. Offline ist kein Löschvorgang.

## Messwertqualität

Geräteerreichbarkeit, Sensorzustand und Messwertqualität unabhängig führen. Pro Quelle sind Typ, Wert, Qualität, Messalter, letzte gültige Messung und bei Bedarf Fehlerursache verfügbar.

| Qualität | Bedeutung |
| --- | --- |
| UNKNOWN | Noch kein belastbarer Wert, auch nach Neustart ohne sichere Altersbasis |
| VALID | Gültig und innerhalb der allgemeinen Frist |
| STALE | Zu alt |
| INVALID | Fehlerhafte Messung |
| UNAVAILABLE | Quelle nicht erreichbar |

Nur VALID innerhalb des zusätzlich zulässigen Controller-Alters ist verwendbar. Jeder Verbraucher kann die allgemeine Frist verkürzen. Bei Ausfall greift die konfigurierte Controller-Fehlerstrategie. Der letzte gute Wert bleibt mit Alter und Fehlerhinweis für die Diagnose sichtbar. Eine neue Fehlermeldung verjüngt ihn nicht.

Alter am Gateway aus gemeldetem Alter bei Versand und monoton verstrichener Zeit seit Empfang schätzen. Übertragungsverzögerung berücksichtigen. Duplikate erneuern die Frist nicht. Timerüberlauf und Neustart testen. Bei abgeleiteten Werten bestimmt der älteste benötigte Eingang die Frische. Fehler erforderlicher Eingänge propagieren. Eine Taupunktberechnung aus 60 s alter Temperatur und 420 s alter Feuchte ist mindestens 420 s alt.

Vorschlag für die Erreichbarkeit: nach drei verpassten Sendefristen STALE, nach zehn OFFLINE, jeweils mit Jitter und Funkreserve. Ein bestätigter Sensorausfall bei weiter sendendem Node führt zu DEGRADED. Diagnosepakete aktualisieren die Erreichbarkeit, aber keine fehlenden Messwerte.

## Anzeige und Veröffentlichung

Webansicht nach lokalem Gerät und RemoteNodes gruppieren, Inhalte bedarfsgerecht laden. Messwerte und Alter einzeln kennzeichnen. Dieselben Quellen in Displays, Controllern, Berechnungen und PropertyResolver anbieten. Diagnosewerte separat auswählen können.

Eine MQTT-Verbindung am Gateway. Pro logischem RemoteNode ein Home-Assistant-Gerät mit stabiler Kennung und Beziehung zum Gateway über via_device. Jede Messgröße einmal veröffentlichen. Verfügbarkeit kombiniert Gateway, Node und Quelle. Ausfall eines Sensors darf gesunde Geschwister nicht sperren. Beim Gateway-Ausfall werden alle abhängigen Geräte unverfügbar. MQTT-Themen, Discovery-Migration und Bereinigung verwaister Entitäten sind vor Umsetzung zu testen.
