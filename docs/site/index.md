# EnvNode

EnvNode ist eine modulare ESP32-Plattform für zuverlässige Umweltmessungen.
Mainboards, Erweiterungsmodule und Sensoren arbeiten mit einer gemeinsamen Firmware.
Messwerte werden über MQTT an externe Systeme weitergegeben, zum Beispiel Home Assistant.

## Classic-Hardware

[Flex Duo mit zwei Modulslots](mainboards/flex-duo/index.md) ·
[Sense Uno mit einem Modulslot](mainboards/sense-uno/index.md) ·
[ORing Power Classic](mainboards/oring-power/index.md)

Für ältere Platinen findest du die passenden Anleitungen unter
[Mini](mainboards/mini/old-revisions.md) und [Weatherstation](mainboards/weatherstation/old-revisions.md).
Die [Mainboardübersicht](mainboards/index.md) ordnet Bausätze, Leerplatinen und Revisionen zu.

## Neu bei EnvNode?

Mit EnvNode kannst du zum Beispiel Temperatur und Luftfeuchte messen, die Werte
im Browser ansehen und später an deine Hausautomation weitergeben. Du stellst den
Aufbau aus passenden Platinen und Sensoren zusammen und richtest ihn über die
Weboberfläche ein.

[Dein erstes EnvNode](getting-started/index.md){ .md-button }
[So arbeitet EnvNode zusammen](concepts/index.md){ .md-button }

Der Einstieg führt dich mit einem Mini und BME280 vom geprüften Aufbau bis zum
ersten lokalen Messwert. Die Gesamtübersicht erklärt Hardware, Firmware und den
Weg der Daten bis zu einer externen Anwendung.

## Was möchtest du mit EnvNode machen?

[Ich möchte messen](applications/measurements.md){ .md-button }
[Ich möchte Relais schalten](firmware/example-relay.md){ .md-button }
[Ich möchte Hardware prüfen oder provisionieren](test-provisioning/index.md){ .md-button }

Wähle zuerst die gewünschte Messgröße und einen dafür unterstützten Sensor.
Die Anwendungsseiten führen zur passenden Einrichtung und Bedienung.
Die [Inbetriebnahmeübersicht](commissioning/index.md) führt zur Einrichtung
der gewählten Sensoren, Module und Displays. Technische Aufbauanleitungen
sind getrennt davon erreichbar.

## Technische Dokumentation

- [Hardwareübersicht](hardware/index.md): Mainboards, Module, Sensoren und Schnittstellen.

- [Kompatibilität](compatibility.md): passende Hardware und Firmware auswählen.
- [Mainboards](mainboards/index.md): Flex Duo, Sense Uno und ORing Power.
- [Aufbauanleitungen](guides/index.md): Bestückung und elektrische Prüfungen.
- [Inbetriebnahme](commissioning/index.md): geprüfte Hardware mit der Software einrichten.
- [Sensorhardware](sensors/index.md): Baugruppen, Sensoranschlüsse und technische Details.
- [Module](modules/index.md): Erweiterungen für zusätzliche Aufgaben.
- [Displays](displays/index.md): Anzeigen und deren Konfiguration.
- [Firmware](firmware/overview.md): EnvNode-Firmware bedienen und herunterladen.
- [Test/Provisioning](test-provisioning/index.md): eigene Testhardware aufbauen, in Betrieb nehmen, Mainboards prüfen und Identitäten schreiben.

## Umfang dieser Dokumentation

Die Dokumentation umfasst EnvNode Flex Duo, Sense Uno, ORing Power,
AnalogHydroPressure, DuoRelay, die dreiteilige Testhardware, die Anbindung normaler I²C-Sensoren und die Firmware.
Flex Duo, Sense Uno, ORing Power, DuoRelay und AnalogHydroPressure besitzen ausgearbeitete Produktseiten.
Sensor- und Displayübersichten sowie eine Firmware-Anleitung ergänzen die Produktseiten.

Die vollständige Station befindet sich noch im Aufbau. Bereits nutzbare Komponenten
werden deshalb einzeln beschrieben und nach ihrer jeweiligen Revision eingeordnet.
RainDetector und SCT013 sind ausdrücklich als Entwicklungsstand gekennzeichnet.
Weitere Entwicklungen werden erst nach Einzelfallprüfung aufgenommen.

[Erlaubte Nutzung und Lizenzbedingungen](license.md)

[Hardware-Schnittstellen und Pinbelegungen](interfaces/index.md)

[Dokumentationsstand und fehlende Anleitungen](guides/status.md) · [Alte Revisionen](guides/old-revisions.md)
