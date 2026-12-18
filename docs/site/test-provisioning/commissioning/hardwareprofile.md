# Controller und Adapter auswählen

Seit Test-Firmware **0.12.0** sind Controller und Input-Adapter getrennte
Hardwareprofile. Sie beschreiben die Prüfvorrichtung; das Mainboard-Prüfprofil
beschreibt weiterhin nur den Prüfling und seine erwarteten Verbindungen.

## Unterstützte Kombinationen

| Auswahl | Besonderheit |
| --- | --- |
| Test-Controller 0.1 (Legacy) | Geführter Input-Selbsttest speist über Controller J3/2 |
| Test-Controller 0.2 (TP2) | Input-Selbsttest speist direkt über TP2/2 TEST_DRIVE |
| Input-Adapter 0.1 (Legacy) | Produzierte ursprüngliche Platine, Teststecker J4 |
| ESP32 DevKitC Adapter 0.3 | Neue Kanalzuordnung, Teststecker J2 mit 2×19 Kontakten |
| ESP32-S3 DevKitC Adapter 0.1 | Ab Test-Firmware 0.21.0 mit Controller 0.2, J3 mit 2×22 Kontakten |

Die beiden bisherigen Adapter mit 38 Sockelkontakten und zwei Referenzkontakten
funktionieren mit beiden Controllerrevisionen. Der passive Moduladapter 0.2
behält seine 1:1-Zuordnung.

Für den [S3-Adapter](../hardware/input-adapter-s3/assembly.md) steht zunächst
der Hardware-Selbsttest zur Verfügung. Die Firmware sperrt den Start einer
Classic-Anschlussprüfung mit dem S3-Adapter auch in der Simulation.
Das Prüfprofil für das Sense Uno S3 steht noch aus.

## Auswahl übernehmen

1. Messung beziehungsweise Selbsttest beenden und alle Messpfade abschalten.
2. Prüfling und Provisioning-Kabel trennen; nur die gewünschte Testhardware aufbauen.
3. Unter **Anschlussprüfung → Testhardware** den tatsächlich aufgebauten Controller
   und den tatsächlich angeschlossenen Adapter wählen.
4. Die getrennte Prüflingsverbindung und Hardwareauswahl bestätigen und
   **Hardware übernehmen** drücken.
5. Anschließend Selbsttest beziehungsweise einen neuen Mainboard-Prüflauf beginnen.

Die Kombination wird in den Tester-Einstellungen gespeichert und nach Neustart
wiederhergestellt. Ohne gespeicherte Auswahl gilt die bisherige Legacy-Kombination.
Es gibt keine automatische Hardwareerkennung. Vor jeder Messung die aktive
Kombination kontrollieren; die Firmware kann falsch angeschlossene Hardware nicht erkennen.

Ein Wechsel verwirft alle Mainboard-Ergebnisse einschließlich Rohwerthistorie und
alle aktuellen Selbsttestergebnisse. Während aktiver Messung oder Diagnose ist er
gesperrt. Scheitert das Speichern, bleiben die vorherige Auswahl und Sitzung erhalten.
Der Wechsel selbst aktiviert keine GPIOs. Selbsttest-Browserdaten sind nach
Hardwarekombination getrennt; geöffnete Selbsttestseiten laden bei einem Wechsel neu.
Die Mainboard-JSON-Datei enthält Fixture-ID und beide ausgewählten Profile.

## Selbsttest am Controller 0.2

TP2 hat **Pin 1 GND, Pin 2 TEST_DRIVE, Pin 3 COM_IN**. TEST_DRIVE liegt hinter
R6 (1 kΩ), vor beiden Output-Multiplexern. Es ist ein geschaltetes Testsignal,
keine permanente 3,3-V-Versorgung.

- **Outputs:** Den jeweils angezeigten GPIO1/GPIO2-, I2C1/I2C2-, J3- oder RST1/RST2-Kontakt mit **TP2/3 COM_IN**
  verbinden. Input-Adapter abziehen. Der Ablauf prüft LOW/HIGH, abgeschalteten
  Output-Pfad und Trennung zu den anderen Output-Kanälen.
- **Inputs:** Adapter anschließen. **TP2/2 TEST_DRIVE** mit genau dem angezeigten
  Socket- oder Referenzkontakt verbinden. Beide Output-Multiplexer bleiben aus;
  die Firmware schaltet nur die passenden Input-Kanäle. Das Signal kommt direkt von TP2/2 am Controller.
- **TP2/1 GND** ist die echte Controllermasse beziehungsweise LOW-Referenz. Diese
  Masse nicht mit MB_GND oder anderen Prüflingskontakten brücken.

Nur die angezeigte Brücke stecken, keinen Prüfling anschließen und vor dem Umstecken
Versorgung ausschalten. Die geführte Seite zeigt die Kontakte passend zur Auswahl.
Die Auswahl 15/50/100 ms und die bestehenden Grenzwerte bleiben verfügbar; für die
praktische Inbetriebnahme hat sich **100 ms** als sinnvoll erwiesen.

### S3-Adapter am Controller 0.2

Wähle **Test-Controller 0.2 (TP2)** und **ESP32-S3 DevKitC Adapter 0.1**.
Übernimm die Kombination und öffne den [Hardware-Selbsttest](selbsttests.md).
Die Liste hat 70 Schritte. Vor jedem Umstecken die Versorgung abschalten.

| Schritt | Kontakt | Verbindung |
| --- | --- | --- |
| 1–22 | Controller-Ausgänge | Adapter abziehen, angezeigten Kontakt mit TP2/3 verbinden |
| 23–66 | Adapter J3.1 bis J3.44 | Adapter anschließen, jeweils einen Stift mit TP2/2 verbinden |
| 67 | Adapter TP1.2, MB_3V3_SYS | TP2/2 an TP1.2, U6/I0 |
| 68 | Adapter TP1.1, MB_GND | TP2/2 an TP1.1, U6/I15 |
| 69–70 | Reset-Ausgänge | Adapter abziehen, angezeigten Reset-Kontakt mit TP2/3 verbinden |

Bei jedem Eingang prüft der Controller zusätzlich den abgeschalteten Pfad und
die übrigen 45 belegten Eingänge. U6/I1 und U6/I14 sind frei.
Die physische Abnahme dieser Kombination steht aus.

## Stand der Abnahme

Der Aufbau aus Test-Controller 0.2 und ESP32 DevKitC Adapter 0.3 wurde
am Mini 0.10 / PCB 0.10.0 funktional geprüft. Dazu gehören die Anschlussprüfung
einschließlich RST1, der Selbsttest beider Reset-Ausgänge sowie das Schreiben
und Rücklesen der Boardidentität über den separaten Provisioning-Bus an
SDA16/SCL5. Die physische Abnahme von Weather 0.4, Flex Duo 0.11.0 und Sense Uno 0.5 steht noch aus.

Die Legacy-Kombination wurde ebenfalls praktisch erprobt. Bei Weather 0.3
wurden Lesen, Schreiben und Persistenz der Boardidentität bestätigt.
Modul-Provisioning ist im gemeinsamen Core angebunden und ebenfalls praktisch bestätigt.

## Reset-Prüfpigtail am Controller 0.2

RST1 (Pinheader) und RST2 (JST-PH) sind parallel: **Pin 1 Prüflings-GND → U1/I0**,
**Pin 2 EN → U1/I15**. Der GND-Kontakt ist ein Messpfad und wird
nicht dauerhaft mit der Controller-Masse verbunden. Die beiden Reset-Prüfungen folgen auf die
Eingangstests. Mit 38-poligem Adapter ergeben sich 64 Schritte, mit S3-Adapter 70.

Ab Test-Firmware 0.15.0 erscheinen beim Controller 0.2 zwei zusätzliche
Output-Selbsttests am Ende der Liste. Jeweils genau einen
Kontakt mit TP2/3 COM_IN verbinden. LOW/HIGH und Trennung zu allen 23 anderen
Output-Pfaden sowie zum abgeschalteten Multiplexer werden geprüft. Kein Prüfling
anschließen. Controller 0.1 bietet diese beiden Pfade nicht an.

Mini 0.10.0 und Weather 0.4 haben eigene Prüf- und Provisioningprofile einschließlich RST1.
