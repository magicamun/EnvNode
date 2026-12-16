# MQTT und Integration

Unter **MQTT** Brokername beziehungsweise IP, Port und gegebenenfalls Zugangsdaten
setzen. Die Netzwerkverbindung und anschließend den MQTT-Verbindungsstatus prüfen.

## Topic-Struktur

Die Topics beginnen mit dem Topic-tauglichen Gerätenamen:

```text
envnode/<device>/...
```

| Aufgabe | Topic |
| --- | --- |
| Sensormessung | `envnode/<device>/sensor/<SensorId>/<measurement-type>` |
| On/Off-Befehl | `envnode/<device>/actuator/<ActuatorId>/cmd/on_off` |
| On/Off-Zustand | `envnode/<device>/actuator/<ActuatorId>/status/on_off` |
| Controller-Befehl | `envnode/<device>/controller/<ControllerId>/cmd` |
| Controller-Status | `envnode/<device>/controller/<ControllerId>/status` |

On/Off-Befehle verwenden `ON` oder `OFF`; Controller-Befehle `START` oder `STOP`.
Ein Controller-STOP ändert nicht dessen dauerhaft konfigurierte Aktivierung.
Sensor-Messungen werden nicht retained veröffentlicht; Aktor- und Controllerstatus
sind retained. Steuerbefehle nicht retained senden, damit kein alter Befehl beim
Wiederverbinden erneut angewendet wird.

## Values und Befehlsrückmeldung

[Values](values.md#uber-mqtt-bedienen) haben eigene Befehl- und Statustopics.
Der Befehl enthält den Optionsschlüssel als Klartext; der retained Status meldet
die tatsächlich angenommene Auswahl zurück. Die Values-Karte zeigt im aktuellen
Quellstand beide Topics und einen Beispiel-Payload.

Ein Value-Befehl wählt einen Modus, ein Aktorbefehl schaltet einen Ausgang und
ein Controllerbefehl startet oder stoppt eine Regel. Diese Befehle sind nicht
untereinander austauschbar. Ein laufender Controller kann eine manuelle
Aktoränderung wieder überschreiben; die Betriebsart daher über den vorgesehenen
Value/Selector ändern. Beim RainDetector entwaffnet eine manuelle Aktoränderung
die Automatik; danach ist Start erforderlich.

Die Versionsnummer eines bereits veröffentlichten Images muss die neueste
Bedienhilfe noch nicht enthalten. Im Zweifel Build-Commit auf der Firmwareseite
und im [Downloadkatalog](downloads.md) vergleichen.

## Erste Kontrolle

1. MQTT-Broker im Gerät konfigurieren und Verbindung prüfen.
2. In einem MQTT-Client `envnode/<device>/#` abonnieren.
3. Messwerte mit der lokalen Seite **Measurements** vergleichen.
4. Aktorbefehle zunächst ohne gefährliche oder empfindliche Last testen.
5. Status nach Neustart und Wiederverbindung kontrollieren.

## Controller in Home Assistant ab EnvNode 0.10.0

Bei aktivierter MQTT-Integration mit Discovery zeigt Home Assistant die
Eingaben der konfigurierten, aktivierten Controller am EnvNode-Gerät an.
Die Regelung und die Prüfung neuer Werte laufen auf dem Gerät weiter.

| Controller | Eingaben | Zusätzliche Anzeige |
| --- | --- | --- |
| Schwellwert | Ein- und Ausschaltschwelle, Schaltrichtung, maximales Messwertalter in ms | Entscheidung und Grund |
| Blink | Ein- und Ausschaltdauer in ms | Phase |
| RainDetector | Flankendauer, absoluter und relativer Frequenzabfall, Regenende, Trockenschwelle, Hysterese, Trockenzeit | Regenstatus, Gültigkeit, Heizung, Heizanteil, Trockenstatus, Benetzungszähler, Betrieb, Zielverfügbarkeit und drei Ereigniszeiten |
| Selector | Auswahl über den zugeordneten Value | Entscheidung |

Beispiel für Controller 1 mit dem Gerätenamen `Garten`:

1. `envnode/Garten/controller/1/parameter/+` und
   `envnode/Garten/controller/1/status` abonnieren.
2. In Home Assistant das maximale Messwertalter auf 15000 ms setzen.
   Direkt per MQTT entspricht das der Nachricht `15000` an
   `envnode/Garten/controller/1/cmd/parameter/max_measurement_age_ms` ohne Retain.
3. Den übernommenen Wert auf
   `envnode/Garten/controller/1/parameter/max_measurement_age_ms` prüfen.
   Ein ungültiger Befehl ändert die Einstellung nicht.

Schwellwerte verwenden die kanonische Einheit der Quelle. Beim Wechsel
zwischen `on_above` und `on_below` tauscht EnvNode die beiden Schwellen,
damit die Hysterese gültig bleibt. Deshalb beide Rückmeldungen prüfen.
Bei veralteten Messwerten kann das Statusfeld `decision` die letzte Entscheidung
enthalten. Home Assistant zeigt dann wie das Display `unknown` an.
Das Feld `reason` liefert beispielsweise `stale_measurement`.

## Anzeigewerte über MQTT

Die Sensortopics enthalten unter anderem die Eingangsspannung des ADS1115
(`input_voltage`), Tankinhalt (`tank_volume`) und Füllgrad
(`tank_fill_percent`). Aktorzustände und Values verwenden ihre bisherigen
Topics. Controller liefern die Anzeigewerte im jeweiligen Status-JSON.
Beim RainDetector sind `rain_start`, `rain_end` und `rain_end_detected`
UTC-Zeitpunkte im ISO-8601-Format oder `null`, solange kein Zeitstempel vorliegt.
`heater_percent` entspricht dem angezeigten Schaltzustand mit 0 oder 100 Prozent.

`envnode/<device>/system/1/status` enthält Ortsdatum,
Firmwareversion, Buildnummer, Git-Commit, Branch, Buildkennung, Gerätenamen,
Hostname und IP-Adresse. Das Gerät sendet bei Verbindung und bei Änderungen
höchstens einmal pro Sekunde ohne Retain. Fehlende Werte sind `null`.
Home Assistant führt diese Angaben als Diagnosewerte.
Die Uhrzeit (`time`) und die Kombination aus Datum und Uhrzeit (`datetime`)
bleiben auf dem Display verfügbar. EnvNode lässt beide im MQTT-Systemstatus
weg, damit die laufende Uhr keine sekündlichen Nachrichten auslöst.

## Örtlicher Druck und Meereshöhendruck

Ab Firmware 0.6.0 veröffentlicht ein Barometer den örtlichen Druck unverändert
als `atmospheric_pressure` und zusätzlich den abgeleiteten Wert als
`sea_level_pressure`. Ohne konfigurierte Sensorhöhe ist der zusätzliche Wert
ungültig. Beide verwenden dieselbe konfigurierte Luftdruckeinheit; Home Assistant
Discovery bietet getrennte Sensoren an.

Der zusätzliche Wert trägt `derived: true`. `derivation` beschreibt
`local_temperature`, `standard_atmosphere` oder bei ungültiger Berechnung `none`.
`reduction_reason`, `temperature_source` und gegebenenfalls `temperature_age_ms`
erklären die Berechnung. Bei fehlenden Eingaben wird `valid: false` ohne numerischen
Wert gesendet. Temperaturwerte werden ausschließlich lokal bezogen.

[Einrichtung und Qualitätsregeln](geo-position-pressure.md)
