# Review RainDetectorController 0.5 – 12. November 2026

Lizenz: siehe LICENSE im Repository.
Prüfstand: gespeicherte Dateien im Branch codex/rain-detector, Schaltplan 10:42,
PCB 11:36 laut Dateistand. Nur Prüfung; Schaltplan und PCB nicht geändert.

## Ergebnis

Noch nicht für Fertigung oder Betrieb mit bestehendem Head freigeben.
DAC, Sollwertteiler, Shunt-Rückkopplung und BD139-Pinbelegung stimmen mit dem
besprochenen Grundprinzip überein. Es bestehen folgende Befunde.

## 1. Blockierend: SENSE und HEATER+ am bestehenden Head vertauscht

Vergleich mit dem bisherigen Controller im selben Branch (HEAD):

| Position auf Controller | Bisher | Jetzt |
| --- | --- | --- |
| rechts, Pad 1 bei 123,715 / 69,560 mm | J1.1 = +5V / HEATER+ | J1.1 = SENSE |
| links, Pad 1 bei 76,565 / 69,560 mm | J2.1 = SENSE | J3.1 = +5V / HEATER+ |
| rechts, Pad 4 | GND | GND |
| links, Pad 4 | HEATER- | HEATER- |

Damit ist es nicht nur eine Umbenennung der Referenzen. Für die bisherige
Head-Paarung liegen die beiden Pad-1-Signale an den jeweils falschen Positionen.
Den bisherigen funktionalen Positionsbezug wiederherstellen: rechts HEATER+/GND,
links SENSE/HEATER-. Die Spiegelung der Platinen im Zusammenbau beachten.
Bestehenden Head nicht vor Korrektur und Durchgangsprüfung verbinden.

## 2. Blockierend: +5V zum Head nicht verbunden

Nach temporärem Flächenfüllen meldet DRC eine offene Verbindung zwischen dem
+5V-Netz vom Versorgungseingang/OPA197 und dem kurzen +5V-Stummel an J3.1.
Dieser Stummel liegt bei 76,565 / 69,560 mm. Nach Korrektur der Head-Pinzuordnung
den Heizungs-Pluspfad vollständig mit angemessener Breite routen; nicht nur den
hier momentan falschen Anschluss verbinden. Emitter und HEATER- sind bereits
mit 0,8 mm geroutet.

## 3. Vor Aufbau ergänzen: Abblockung des OPA197

C1 liegt an 3,3 V beim Timer, C3 an 3,3 V beim DAC. Keiner davon blockt die
5-V-Versorgung des OPA197 ab. 100 nF zwischen U3.7 und U3.4 vorsehen, mit kurzen
Verbindungen direkt am IC. Lokale Stützung der 5-V-Einspeisung nach Leitungsaufbau
vorsehen. C2 = 10 µF parallel R4 = 1 kOhm ist korrekt der Sollwertfilter.

## 4. Vor unbeaufsichtigtem Betrieb: unabhängige Abschaltung fehlt

Es gibt nur I²C plus Frequenzanschluss, keinen unabhängigen HEATER_EN-/Clamp-Pfad.
DAC7571 startet bei seiner eigenen Versorgungseinschaltung mit null, behält aber
bei reinem ESP32-Reset oder I²C-Verlust unter Umständen den letzten Wert. Eine
sichere Abschaltung bei diesen Fehlern wird vom aktuellen Schaltplan nicht erreicht.
Für beaufsichtigte Laborversuche Abschaltmöglichkeit der Versorgung vorsehen;
vor Feld-/unbeaufsichtigtem Einsatz Hardwarefreigabe und Timeout auslegen.

## 5. Layoutverbesserung: Shunt-Massebezug

Der positive Messabgriff U3.2 verzweigt direkt am oberen R7-Pad; das ist gut.
R7 unten, Sollwertteiler, Opamp, Timer und Stecker verwenden momentan dieselbe
beidseitige GND-Zone ohne erzwungenen Kelvin-Massebezug. Analoge Referenzmasse
von R4/C2/U3 separat an R7 unten führen; Heizrückstrom von dort breit zum
Versorgungseingang. Timer-/SENSE-Masse nicht als Heizstromrückleitung benutzen.
Eine gemeinsame Zone erzwingt weder den Sternpunkt noch die Stromaufteilung.
Keine pauschale Auftrennung in Inseln ohne einen durchdachten Verbindungsort.

## 6. Noch offene Nachweise des Schaltungskonzepts

- 12-Ohm-Array liefert direkt an 5 V ca. 2,08 W. Mit BD139 und Shunt bleibt weniger
  Spannung für den Head. Der erste konservative Analogbereich bis 350 mA
  Emitterstrom erreicht weniger als 1,47 W im Head (Basisstrom abziehen).
  Der alte 100-%-Heizwert ist noch nicht zugesichert; Entscheidung zur
  Vollleistung vor Fertigung treffen, wenn die bisherige Trocknungsleistung nötig ist.
- Stabilität von OPA197 + BD139 unter Last ist nicht durch ERC/DRC bewiesen.
  Kompensation, Überschwingen, Lastunterbrechung und Wiedereinstecken untersuchen.
  C2 filtert den Sollwert, ist keine automatische Regelkreiskompensation.
- Der Shunt misst beim BD139 Emitterstrom, nicht exakt Heizstrom. Verlustmaximum
  im normalen Heizpfad ca. 0,51 W; Kurzschlusslast kann deutlich höhere
  Transistorverlustleistung ergeben. Thermik und Schutz separat nachweisen.
- ADC-/Strom-/Temperatur-Testpunkte sind für Bring-up sinnvoll: DAC_OUT,
  Sollwert U3.3, Emitter R7 oben, GND R7 unten, HEATER- und +5V.

## Automatische Prüfungen

KiCad 10.0.5:

- ERC, alle Schweregrade einschließlich Ausschlüssen: 0 Verstöße.
- DRC mit temporärem Flächenfüllen: 0 sonstige Verstöße, 1 offene Verbindung (+5V).
- Schaltplan-/PCB-Parität: 0 Befunde.
- Projektseitig deaktivierte DRC-Kategorien bleiben deaktiviert (u.a. fehlender
  Courtyard, Textgrößen und Footprint-Filter). Daher keine pauschale Fertigungsfreigabe.

Die gespeicherte PCB hatte noch keine gefüllte GND-Zone. Für die DRC-Prüfung wurde
nur im Speicher gefüllt, nicht ins Original gespeichert. Innerhalb der Sandbox
stürzte KiCad bei DRC ab; derselbe lesende Aufruf außerhalb der Sandbox lief
anschließend durch. Berichte: /tmp/rain-erc.json und /tmp/rain-drc-full.json.

## Nachprüfung – gespeicherter Stand ca. 12:29

ERC: 0 Verstöße. DRC mit temporärem Flächenfüllen: 0 Verstöße, 0 offene
Verbindungen, 0 Paritätsbefunde. Der offene +5V-Pfad ist geschlossen. C4 = 100 nF
liegt jetzt an U3-Versorgung +5V/GND. Keine Änderungen an den Quelldateien vorgenommen.

Die Head-Pinzuordnung ist weiterhin nicht kompatibel zur bisherigen Rev. 0.4:

| Steckplatz (unveränderte Koordinaten) | Pad | Erforderlich laut bisherigem Controller | Aktuell |
| --- | --- | --- | --- |
| rechts J1 | 1 | +5V / HEATER+ | HEATER- |
| rechts J1 | 4 | GND | GND |
| links J3 | 1 | SENSE | +5V |
| links J3 | 4 | HEATER- | SENSE |

Damit bleibt 5 V an der bisherigen SENSE-Position. Vor Anschluss eines bestehenden
Heads diese drei Zuordnungen korrigieren und erneut routen. ERC/DRC können eine
solche externe Schnittstellenverwechslung nicht erkennen. Frühere Hinweise zu
Massebezug, Abschaltung, Regelkreisstabilität und Vollleistung bleiben offen.

## Dritte Prüfung – Head-Anschluss korrigiert

J1 rechts: Pin 1 +5V/HEATER+, Pin 4 GND. J3 links: Pin 1 SENSE, Pin 4 HEATER-.
Die gespeicherten PCB-Padpositionen und Signale entsprechen jetzt wieder der
bisherigen Head-Schnittstelle. +5V, HEATER- und Emitter sind mit 0,8 mm geroutet.
C4 blockt die OPA197-Versorgung ab.

ERC: 0 Verstöße. DRC mit temporär gefüllten Zonen: 0 Verstöße, 0 offene
Verbindungen, 0 Schaltplan-/PCB-Paritätsbefunde. Berichte /tmp/rain-erc-3.json
und /tmp/rain-drc-3.json. Quellschaltplan/PCB unverändert gelassen.

Die konkreten Anschluss-/Routingbefunde sind damit erledigt. Offene
Konzeptnachweise (Kelvin-Massebezug, unabhängige Abschaltung, Stabilität,
Thermik und volle Trocknungsleistung) sind dadurch nicht als erledigt bewertet.
