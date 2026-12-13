# Ein Mainboard prüfen

Der Test-Controller 0.2 mit ESP32 DevKitC Adapter 0.3 wurde am Mini 0.10
einschließlich Diodenpfaden und RST1 praktisch geprüft. Vor einer Bewertung
zunächst
[Controller, Adapter und Pigtails prüfen](../commissioning/selbsttests.md).

## Prüfling vorbereiten

- Boardtyp, Hardware- und PCB-Revision eindeutig feststellen.
- **ESP32 aus dem Prüfling entfernen.** USB, externe Versorgung, Sensoren,
  Aktoren und eingesteckte Module entfernen; der Prüfling bleibt spannungslos.
- Provisioning-Kabel vollständig abziehen. Es ist kein Messpigtail und verbindet
  gegebenenfalls zusätzliche Masse-/Versorgungspfade.
- Den gewählten Adapter mit dem Controller verbinden und korrekt
  orientiert auf den 38-poligen ESP32-Steckplatz des Prüflings setzen.
- Bei Profilen mit 40 Eingängen das zweipolige Referenzkabel zusätzlich an den
  Mainboard-Messanschluss stecken: TP1/1 `MB_GND`, TP1/2 `MB_3V3_SYS`.
  Diese Referenzen sind Prüflingskontakte; keine zusätzliche Brücke zur echten
  Controllermasse herstellen. Die Dioden auf dem Mainboard liegen im Prüfpfad.

Vor dem Aufbau die Versorgung ausschalten. Die Testhardware anschließend versorgen,
den Prüfling weiterhin ohne eigene Versorgung lassen.

## Boardprofil und Betriebsart wählen

**Anschlussprüfung** (`/test`) öffnen. Auf echter Testhardware ist beim Start
**Reale Messung · ausgewählte Testhardware** ausgewählt. Den sichtbaren
Modushinweis kontrollieren. Die Betriebsart wird nicht als Geräteeinstellung
persistiert; nach Neustart gilt wieder reale Messung.

Board und genaue Revision aus der Liste auswählen und **Board laden / neuer Testlauf**
drücken. Der Katalog zeigt Remote- und eingebaute Profile an. Das geladene Profil,
dessen Quelle und PCB-Revision stehen unter **Quelle der Prüfdaten**. Die Zeichnung
zeigt das zu prüfende Board von oben, nicht die Unterseite des Adapters.

Eingebaute Profile sind Weather 0.2 / PCB 0.2.1, Weather 0.3 / PCB 0.3.0,
Mini 0.8 / PCB 0.8.1 und Mini 0.9 / PCB 0.9.0 sowie ab Test-Firmware 0.15.0
Mini 0.10 / PCB 0.10.0 und Weather 0.4 / PCB 0.4. Der geplante Tester 0.18.0 ergänzt Flex Duo 0.11 / PCB 0.11.0 und Sense Uno 0.5 / PCB 0.5. Beide verwenden JST-PH an TP1. RST1 ist mechanisch gleich. Weitere Remote-Einträge müssen
zum unterstützten Profilformat und zur 38-/40-Eingangs-Hardware passen.

Die **Simulation** ist ein ausdrücklich anderer Modus. Dort werden die Sollverbindungen
als Messwerte nachgebildet; optionale Unterbrechung/Zusatzverbindung dienen dem
Test der Oberfläche. Es werden keine GPIOs angesteuert. **Ein Moduswechsel verwirft
alle bisherigen Ergebnisse**, auch wenn dasselbe Board geladen bleibt.

![Tester-Weboberfläche mit der Auswahl von Controller, Adapter, Betriebsart und Boardrevision](../../assets/images/tester/anschlusspruefung-auswahl.png)

*Tester-Firmware 0.15.0 im Simulationsmodus. Geladen ist EnvNode Weather 0.2
mit PCB 0.2.1. Die Oberfläche fordert dazu auf, den GPIO-Pigtail mit GPIO16 zu verbinden.*

### Bereits bestückte Mainboards mit ORing

Die vollständige Anschlussprüfung für die Fertigung erfolgt vor der
ORing-Montage. Danach folgt ein Versorgungstest am bestückten Board.
Bei [ORing Power Classic 0.2](../../mainboards/oring-power/bringup-0.2.md) bleiben J2 und J3 während der passiven Anschlussprüfung offen. Der Vergleich mit der Prüfung vor der Montage steht aus.

## Einen Anschluss prüfen

1. Anschluss in der Liste auswählen. Die Anwendung nennt den passenden GPIO-,
   I²C- oder Modul-Pigtail und markiert die zu prüfende Buchse im Boardbild.
2. Nur den geforderten Pigtail an diese Buchse stecken. Die übrigen Messpigtails
   bleiben frei; mehrere gleichzeitig verbundene Pigtails können zusätzliche Wege erzeugen.
3. Den spannungslosen Aufbau, den entfernten ESP32 und die richtige Verbindung
   mit der Checkbox bestätigen.
4. **Verbunden – Prüfung starten** drücken. Die Firmware misst jeden Kontakt gegen
   alle 38 beziehungsweise 40 Eingänge. Bei vierpoligen Anschlüssen sind das
   152/160 Einzelprüfungen, beim 14-poligen Modulanschluss 532/560.
5. Auf den Abschluss warten. Der Messpfad wird danach deaktiviert. Ergebnis ansehen.
6. Erst dann umstecken und den nächsten Anschluss auswählen. **Nächster Anschluss**
   sucht einen noch ungeprüften Eintrag; freie Auswahl und Wiederholung sind möglich.

Es gibt absichtlich keinen „Alle prüfen“-Knopf: Das Umstecken ist ein manueller
Arbeitsschritt. Die Firmware kann bei elektrisch identischen Buchsen nicht sicher
erkennen, ob tatsächlich zur nächsten Buchse umgesteckt wurde.

## Was elektrisch gemessen wird

Die Fixture-Tabelle übersetzt logische Kontakte in Multiplexer und Kanal.
Der Messtreiber kennt dabei **keine erwarteten Verbindungen**: Er misst erst LOW,
dann HIGH und gibt ausschließlich „verbunden“, „getrennt“ oder „Messfehler“ zurück.
Die darüberliegende Prüfmatrix vergleicht dieses Ergebnis mit dem Board-Prüfprofil.

Pro Phase werden acht ADC-Werte mit mindestens 2 ms Abstand erfasst, nach zunächst
100 ms Einschwingzeit sowohl für LOW als auch für HIGH. Vorläufige Grenzwerte:

| Beobachtung | Treiberergebnis |
| --- | --- |
| Alle LOW-Werte ≤ 200 und alle HIGH-Werte ≤ 200 | Getrennt |
| Alle LOW-Werte ≤ 200 und alle HIGH-Werte 800–3800 | Verbunden |
| LOW zu hoch, HIGH im Zwischenbereich, instabile/grenzübergreifende Werte oder Sättigung | Messfehler |

Ein vierpoliger Anschluss benötigt damit ungefähr 40 Sekunden, ein Modulanschluss
etwa zwei bis zweieinhalb Minuten; Web- und Messschleife laufen währenddessen weiter.

Jeder Pfad wird nach Auswertung abgeschaltet. Ein interner Messpfad darf höchstens
500 ms dauern; auch die Prüfsteuerung hat eine Fehlerzeitgrenze. **Abbrechen** und
WLAN-Verlust geben die Hardware frei. Die Oberfläche sendet beim Verlassen während
eines Laufs zusätzlich einen bestmöglichen Abbruch.

Die LOW/HIGH-Messung ist eine Kontaktprüfung, keine Widerstandsmessung und keine
Prüfung aktiver Boardfunktionen. Dioden, Pull-ups, Kapazitäten und weitere reale
Schaltungspfade beeinflussen die Messwerte. Die Grenzen sind noch nicht an allen
Mainboards validiert. Ein Messfehler ist deshalb zunächst zu untersuchen; er darf
nicht durch Simulation oder pauschales Ignorieren in „bestanden“ verwandelt werden.

## EEPROM: gerichtete Pfade statt vermeintlicher Kurzschlüsse

Das bestückte EEPROM kann bei ausgeschaltetem Mainboard von **GND nach I2C0_SDA
und I2C0_SCL** leiten. Diese Pfade werden nicht pauschal als normale Durchverbindung
freigegeben. Für die vier oben genannten Revisionen prüft die Firmware beide Richtungen:

1. Bei einem GND-Kontakt wird der leitende Weg zu SDA/SCL beobachtet. Zunächst steht
   dort `D?`; der Kontakt bleibt unvollständig.
2. Anschließend eine **I2C0-Buchse** prüfen. Derselbe Pigtail speist jetzt unter anderem
   SDA und SCL; die Socket-GND-Kontakte müssen jeweils getrennt bleiben (`S`).
3. Zugleich müssen die direkten Verbindungen SDA → Socket-Pin 33 und SCL → Pin 36
   vorhanden sein. Eine unterbrochene Leitung darf keinen Sperrnachweis vortäuschen.
   Auch der ursprüngliche GND-Kontakt benötigt seine positiven Verbindungen.
4. Nach vollständiger Gegenprüfung werden die vorhandenen `D?`-Zellen automatisch
   zu `D`. Das gilt auch für bereits geprüfte Anschlüsse. SDA und SCL werden getrennt bewertet.

**Praktisch:** Früh eine I2C0-Buchse vollständig prüfen, danach die übrigen Anschlüsse.
Die Reihenfolge bleibt frei; ein Modulanschluss mit denselben Signalen kann ebenfalls
Gegenprüfungen liefern. Es ist keine zusätzliche Brücke oder Umverdrahtung nötig.
Es wird weiterhin pro Anschluss nur der geforderte Pigtail angeschlossen.

Leitet eine Gegenrichtung, wird dies als Fehler angezeigt und auch die zugehörigen
Vorwärtsbewertungen werden rot. Gute Messungen an anderen Buchsen überstimmen
solche Fehler nicht. Beim erneuten Start eines Anschlusses werden dessen alte
Gegenprüfungsnachweise sofort verworfen. Abgebrochene oder nur teilweise geprüfte
Anschlüsse liefern keine gültigen Nachweise; fehlende Vorwärtsleitung oder uneindeutige
ADC-Werte bleiben Fehler.

Die ergänzenden Regeln sind an die vier bekannten, elektrisch unveränderten
Boardprofile gebunden und gelten ebenso für deren identische Remote-Profile.
Unbekannte Revisionen erhalten keine automatische Ausnahme. Die veröffentlichten
Verbindungsmatrizen bleiben unverändert. Es handelt sich um einen gerichteten
Leitnachweis, **keine Messung der Dioden-Flussspannung** und keinen funktionalen
I²C-/EEPROM-Test. Die separaten TP1-Referenzdioden werden weiterhin nur in der
vorgegebenen Vorwärtsrichtung geprüft.

In der Simulation ergänzt **Gerichtete Sperrpfade überbrückt** gezielt Fehler in diesen
Gegenrichtungen. Die normale Simulation bildet die gerichteten Pfade korrekt nach.
Das ersetzt die noch ausstehende Abnahme am echten Mainboard nicht.

## Zusätzlicher Pfad GND → 3V3_SYS

Die Tester-Firmware prüft diesen gerichteten Versorgungspfad bei Weather 0.3,
Weather 0.4 und Mini 0.10 / PCB 0.10.0 sowie ab 0.18.0 bei Sense Uno 0.5 und Flex Duo 0.11. Am Mini 0.10 leitet der Pfad im
Diodentest bei etwa 0,70 V und sperrt in Gegenrichtung.

Die Vorwärtsmessung erreicht über die vorhandene Referenzdiode D2 den Eingang
`MB_3V3_SYS` (39). Zur Gegenprüfung speist die Firmware den **3V3_SYS-Kontakt des
jeweiligen Pigtails** und misst gegen die normalen GND-Kontakte am ESP32-Socket.
Der geschützte Referenzeingang wird niemals als Ausgang verwendet.

Ein GPIO-Anschluss enthält bereits beide benötigten Quellen: GND und 3V3_SYS.
Ebenso enthalten sie die I²C- und Modulanschlüsse. Es ist keine neue Verdrahtung
nötig. Für einen gültigen Nachweis müssen die direkten GND-Verbindungen und der
positive Pfad 3V3_SYS → Referenzeingang 39 vorhanden sein. Ohne Referenzkabel bleibt
die Bewertung unvollständig beziehungsweise die erwartete Referenzverbindung fehlerhaft.
Eine leitende Rückrichtung bleibt ein Fehler. Nachweise werden bei Wiederholung
wie bei den I2C0-Pfaden neu berechnet.

`D` am Eingang `MB_3V3_SYS` bestätigt damit den gerichteten **Versorgungspfad**;
die Rückwärtsschutzfunktion der Referenzdiode selbst wird weiterhin nicht geprüft.
Die elektrische Abnahme dieser erweiterten Auswertung erfolgt am echten Board.

## LEDs, Matrix und Gesamturteil

![Prüfergebnis für GPIO16 mit rot markiertem Kontakt im Boardbild und Fehlerstatus in der Anschlussliste](../../assets/images/tester/anschlusspruefung-ergebnis.png)

*Beispiel aus der Simulation. Nach der Prüfung meldet die Anschlussliste für
GPIO16 einen Fehler. Im Boardbild ist der unterbrochene Kontakt rot markiert.*

![Ausschnitt der Prüfmatrix mit rotem Kreuz für den fehlenden Durchgang von Kontakt 1 zu Prüfeingang 14](../../assets/images/tester/anschlusspruefung-matrix.png)

*Die Matrix zeigt, welcher Vergleich fehlgeschlagen ist. Beim simulierten
Fehler fehlt für Kontakt 1 (GND) unter anderem der Durchgang zu Prüfeingang 14.
Weitere Spalten lassen sich in der Weboberfläche horizontal einblenden.*

| Anzeige | Bedeutung |
| --- | --- |
| Grau / `·` | Noch nicht geprüft |
| Grün / `●` | Erwarteter Durchgang vorhanden |
| Grün / `○` | Erwartete Trennung vorhanden |
| Rot / `!` | Unerwarteter Durchgang |
| Rot / `×` | Erwarteter Durchgang fehlt |
| Rot / `E` | Messfehler / uneindeutige Messung |
| Orange / `D?` | Vorwärts leitender Board-Pfad; gültiger Anschluss- oder Gegenprüfungsnachweis fehlt |
| Grün / `D` | Gerichteter Board-Pfad mit bestätigter Sperrrichtung und positivem Anschlussnachweis |
| Grün / `S` | In der vorgeschriebenen Sperrrichtung getrennt; allein noch kein vollständiger Diodennachweis |
| Orange / unvollständig | Positiver Prüfpfad oder erforderliche gerichtete Gegenprüfung fehlt |

Blaue Markierungen zeigen den gerade geprüften Kontakt. Die Anschlussliste hält
die Ergebnisse der zuvor geprüften Buchsen; eine Wiederholung ersetzt die Messwerte dieses Anschlusses. Abhängige
Bewertungen gerichteter Pfade werden dabei ebenfalls neu berechnet. Ein Gesamturteil ist erst nach allen geforderten
Anschlüssen sinnvoll. Übersprungene Modulanschlüsse bleiben ungeprüft und führen
nicht zu einem vollständigen „bestanden“.

Bei älteren Revisionen fehlt ein separater `3V3_SYS`-Referenzanschluss. Solche
Kontakte bleiben je nach Profil ausdrücklich unvollständig prüfbar. Die vier
Steckerkontakte einfach fehlerfrei durchzulaufen, beweist ohne einen positiven
Prüfpfad noch keinen Durchgang dieses Kontakts.

## Platine dem Prüflauf zuordnen

Beim Laden des Prüfprofils erzeugt der Tester eine Prüflauf-ID. Eine Platine mit
EEPROM-UUID kann vor oder nach der passiven Anschlussprüfung zugeordnet werden.
Dafür muss dieselbe physische Platine angeschlossen sein. Pigtail und
Referenzkabel trennen, dann das Provisioning-Kabel anschließen. **EEPROM lesen und
Platine zuordnen** wählen, die angezeigte UUID prüfen und die Zuordnung bestätigen.
Für eine weitere passive Messung zunächst das Provisioning-Kabel wieder trennen.

Der Status direkt beim Download zeigt, ob die EEPROM-UUID in den JSON-Export
übernommen wird. Bei bestätigter Zuordnung steht die UUID neben der Prüflauf-ID.

Ein Prüflauf ist auch ohne UUID möglich. Eine bestehende Altidentität erhält ihre
UUID durch bestätigte Provisionierung mit dem vorhandenen Profil und den
übernommenen Fertigungsdaten. Bei einem EEPROM-Tausch erhält das neue EEPROM eine
eigene UUID. Bereits exportierte Läufe behalten ihre ursprüngliche Zuordnung.

## Prüfprotokoll herunterladen

**Prüfprotokoll herunterladen (JSON)** exportiert den gesamten aktuellen Boardlauf,
auch wenn er noch nicht vollständig ist oder abgebrochen wurde. Während einer
laufenden Anschlussmessung ist der Download gesperrt. Die Ausgabe enthält:

- `runId` als stabile ID des Laufs und `boardIdentity.uuid` als bestätigte
  EEPROM-UUID. Ohne Bestätigung ist `boardIdentity` gleich `null`. In älteren
  Dateien können diese Felder fehlen. `board.id` bezeichnet weiterhin das Prüfprofil.
- Firmwareversion, Build-/Commitkennung, tatsächlichen Messmodus und Fixture;
- Boarddefinition einschließlich Revision, Profilquelle, Prüferwartungen und
  Socket-/Referenzzuordnung;
- alle Anschluss- und Kontaktbewertungen, vollständig ausgewertete Matrizen und
  die ursprünglichen Beobachtungscodes vor gerichteter Neubewertung;
- die gerichteten Gegenprüfungsnachweise und verwendeten ADC-Grenzen;
- zu auffälligen Messungen (`E`, `!`, `×`) die vorhandenen LOW/HIGH-Einzelwerte,
  Fehlergrund, Eingang, Versuchskennung und Erfassungszeit als Geräte-Uptime.

Die **letzten 128 auffälligen Messungen** werden speicherbegrenzt aufbewahrt.
Eine erfolgreiche Wiederholung entfernt diese historischen Beobachtungen nicht;
aktuelle Matrizen und alte Versuche sind im Protokoll getrennt zu lesen. Wenn ältere
Einträge überschrieben werden, nennt `diagnostics.dropped` die Anzahl. Unauffällige
Messungen behalten ihren Ergebniscode, aber keine ADC-Einzelwerte. Simulation und
Backends ohne Rohwerterfassung liefern leere Wertefelder, keine erfundenen Messwerte.

`low-not-low` bezeichnet eine zu hohe LOW-Phase, `high-ambiguous` eine uneindeutige
HIGH-Phase. Die Einzelwerte unterscheiden Zwischenpegel, Schwankungen und Sättigung.
`timeout`, `selection-failed` und `unavailable` kennzeichnen fehlende oder unvollständige
Messwerte. Teilweise erfasste Phasen enthalten nur die tatsächlich gelesenen Werte.

Der Browser lädt kleine, unveränderliche Abschnitte und setzt daraus eine JSON-Datei
zusammen. Dabei wird weder umgeschaltet noch erneut gemessen. Ändert ein anderer
Browser die Sitzung während des Downloads, wird der Export abgelehnt. Das Board
bleibt auf dem ausgewählten Anschluss stehen. Die Uhrzeit der Dateierstellung kommt
vom Browser; Versuchszeitpunkte sind Uptime-Werte und keine Kalenderzeit.

Ergebnisse und Rohwerthistorie liegen im ESP32-RAM. Neustart, neuer Boardlauf oder
Moduswechsel löschen sie. Der Download speichert die Datei auf dem Computer; eine
Speicherung im EEPROM des Prüflings ist nicht implementiert. Das Selbsttest-Protokoll
bleibt ein eigener Download. Rohwerte älterer Firmwarestände lassen sich nicht
nachträglich rekonstruieren.

Die Hardwarekombination vor der ersten Messung unter
[Controller und Adapter](../commissioning/hardwareprofile.md) auswählen und bestätigen.
