# RainDetector: kontinuierliche Heizungsregelung – Entwurf A

Stand: 11. November 2026. Arbeitsentwurf im Branch `codex/rain-detector`.
Lizenz: siehe LICENSE im Repository (LicenseRef-EnvNode-Use-and-Redistribution-1.0).

Montagevorgabe: SOT-23-6 ist die kleinste akzeptierte Bauform. Keine kleineren
Gehäuse oder nur über verdeckte Anschlüsse lötbaren Alternativen vorsehen.
SOIC und bedrahtete Leistungstransistoren sind bevorzugt.

## Ziel und Abgrenzung

Kontinuierlicher, einstellbarer Heizstrom ohne periodisches Schalten des Heizpfads.
Vorhandener Head 0.2 und Controller-Mechanik 0.4 bleiben Referenz. Noch kein
fertigungsfreigegebener Schaltplan, keine PCB- oder Firmwareänderung. Die hier
angegebenen Startwerte sind vor einer PCB-Umsetzung zu simulieren und zu messen.

Das vorhandene Array bleibt: fünf parallele Stränge zu je vier 15-Ohm-Widerständen,
insgesamt 12 Ohm. An idealen 5 V: 416,7 mA und 2,083 W. Die Heizleistung ist bei
kontinuierlicher Versorgung I²R, bei Spannungsvorgabe U²/R. 50 % Leistung benötigen
70,71 % des bisherigen Vollstroms bzw. der Vollspannung, nicht 50 %.

## Schaltungsentscheidung

Ein externer I²C-DAC erzeugt den Sollwert. Eine lokale analoge Rückkopplung regelt
über einen Lineartransistor den Strom. Gegenüber dem zunächst diskutierten
Spannungsregler ist der Stromregler mit dem vorhandenen Low-Side-Heizanschluss
besonders einfach aufzubauen und liefert zugleich einen Messpunkt für den Strom.
Bei annähernd konstantem Widerstand sind Strom- und Spannungsregelung für die
Heizwirkung gleichwertig. Eine direkte Temperaturregelung ist ein späterer,
übergeordneter Regelkreis und erfordert eine Temperaturmessung am Head.

```text
3V3 -> DAC7571 -> Sollwertteiler + Tiefpass -> (+) OPA197
                                                 | Ausgang -> Basiswiderstand -> BD139
                                  (-) <----------| Emitter / Shunt oben

5V -> vorhandenes Head-Heizarray (12 Ohm) -> HEATER- -> BD139 Kollektor
                                                        Emitter -> 0,22 Ohm -> GND_HEAT

I²C SDA/SCL -> DAC; RAIN_FREQ bleibt separater GPIO-Eingang.
Head-Elektroden GND/SENSE bleiben unverändert.
```

BD139 ist der gut lötbare Referenztransistor für den ersten analogen Aufbau,
noch keine abschließende Bauteilfestlegung für die nächste Controllerrevision.
Er hat gegenüber einem MOSFET einen Basisstrom und einen größeren Spannungsbedarf.
Falls sich dies für Maximalleistung bzw. Genauigkeit als nachteilig erweist,
bleibt dieselbe Regelstruktur mit einem für DC-Linearbetrieb nachgewiesenen
MOSFET möglich. Der vorhandene AO3400A wird nicht ungeprüft zum Lineartransistor.

## Bauteile und Startwerte für einen Laboraufbau

| Funktion | Kandidat / Startwert | Begründung / Grenze |
| --- | --- | --- |
| DAC | TI DAC7571, 12 Bit, SOT-23-6, 3,3 V | Ausgang startet bei Code null; keine Wiederherstellung eines gespeicherten Heizwerts. Kleinster IC des Entwurfs; Adapterplatine für ersten Aufbau möglich. |
| Fehlerverstärker | TI OPA197, SOIC-8, Versorgung 5 V | Rail-to-rail-Eingang bis Masse; mindestens 4,5 V Versorgung berücksichtigen. |
| Lineartransistor | onsemi BD139, TO-126 | Drahtanschlüsse, Datenblatt mit DC-SOA. Verlustleistung und Basisansteuerung prüfen. |
| Strommesswiderstand | 0,22 Ohm, 1 %, mindestens 0,5 W | Bei 0,4 A ca. 88 mV / 35 mW; Kelvin-Anschluss. |
| Sollwertteiler | oben 36,5 kOhm, unten 1 kOhm | Bei 3,3 V DAC-Ausgang ca. 88 mV, also 0,4 A Emitterstrom. Werte und Versorgungstoleranzen begrenzen den Sollwert, ersetzen keinen unabhängigen Kurzschlussschutz. |
| Sollwertfilter | 10 µF parallel zum unteren Teilerwiderstand | Thevenin-Widerstand ca. 973 Ohm: Zeitkonstante ca. 9,73 ms. Unterdrückt DAC-Updateimpulse; langsame Rampen zusätzlich per Firmware. Kondensatorleckstrom berücksichtigen. |
| Basiswiderstand | 100 Ohm als Startwert | Ansteuerreserve bei geringem Stromverstärkungsfaktor nachweisen. Nicht als final kompensierter Regelkreis zu verstehen. |
| Basis-Emitter-Widerstand | 10 kOhm als Startwert | Definierter passiver Aus-Zustand bei hochohmigem Treiber; Basis-Emitter-Widerstand verändert die genaue Shuntstrombilanz. |
| Abblockung | je IC 100 nF, lokale Stützung separat | Kapazität, Leitungsinduktivität und Reglerstabilität im Aufbau prüfen. |

Der DAC7571 nutzt seine Versorgung als Referenz. Ein eigener ruhiger 3,3-V-Zweig
bzw. geeignete Filterung ist vorzusehen; sonst wird Versorgungsschwankung zum
Sollwertfehler. Kein fortlaufendes Neuschreiben unveränderter DAC-Werte.
I²C-Pull-ups nur zur 3,3-V-Schiene; Adresse und vorhandene Buslast vor Auswahl prüfen.

Wichtig: Beim BJT misst der Emittershunt I_E, nicht exakt den Heizstrom I_C.
I_C = I_E - I_B. Der Unterschied ist temperatur- und bauteilabhängig. Für präzise
Leistungsdiagnose deshalb Heizspannung und/oder den tatsächlichen Laststrom separat
messen. I_E darf nicht ohne Kennzeichnung als gemessener Heizstrom publiziert werden.
Die ±65-mA-Angabe des OPA197 ist eine typische Kurzschlussstromangabe und keine
zugesicherte Daueransteuerfähigkeit; Ausgangsspannung und Temperatur bei realem
Basisstrom müssen geprüft werden.

## Leistung und thermische Bilanz

Idealisiert, ohne Basisstrom und mit 5 V Versorgung:

| Heizstrom | Heizspannung am Array | Wärme im Head | Verlust im Shunt | Verlust Lineartransistor |
| --- | --- | --- | --- | --- |
| 100 mA | 1.20 V | 0.120 W | 0.002 W | 0.378 W |
| 200 mA | 2.40 V | 0.480 W | 0.009 W | 0.511 W |
| 300 mA | 3.60 V | 1.080 W | 0.020 W | 0.400 W |
| 350 mA | 4.20 V | 1.470 W | 0.027 W | 0.253 W |
| 380 mA | 4.56 V | 1.733 W | 0.032 W | 0.135 W |

Die Stromwerte sind Rechenpunkte, keine zugesicherte Erreichbarkeit. Insbesondere
380 mA erfordern nur ca. 356 mV Kollektor-Emitter-Spannung; hier ist der BD139
bereits nahe der Sättigung. Basisstrom und Versorgungseinbruch verschlechtern die
Reserve. Erster geregelter Testbereich: 0 bis 350 mA, entsprechend bis ca. 1,47 W.
Das ist ausdrücklich weniger als die bisherige Vollleistung.

Das Verlustmaximum des Transistors beträgt näherungsweise
5² / (4 × (12 + 0,22)) = 0,511 W bei ca. 205 mA. Der BD139 hat laut Datenblatt
100 K/W RthJA unter dessen Bedingungen: grob 51 K Temperaturanstieg ohne weitere
Kühlung. Gehäuse, Platinenmontage und Sonne können das Ergebnis verändern.
Kühlmöglichkeit, Abstand zur Messstufe und Temperaturmesspunkt vorsehen; Wärme
nicht über Befestigungsteile direkt zur Messfläche leiten.

### Die bisherige Vollleistung bleibt ein eigenes Abnahmekriterium

Die 2,08 W werden nicht stillschweigend als 1,47 W neu definiert. Drei mögliche
Abschlüsse des Entwurfs sind gegeneinander abzuwägen:

1. DC-linear geeigneter Logic-Level-MOSFET mit wesentlich weniger Spannungsreserve
   statt BD139. Auch mit MOSFET bleiben Shunt- und Leitungsverluste; exakt 5 V am
   Head sind aus exakt 5 V Versorgung mit Serienregler nicht erreichbar.
2. Separater, vollständig durchgeschalteter Vollleistungszweig bei 100 %, analoger
   Zweig bei Teilleistung. Kein PWM-Betrieb, sondern einmaliger Betriebsartenwechsel.
   Hardwareverriegelung und Begrenzung des Reglerintegrators sind dafür erforderlich;
   kein ungeregeltes Parallelschalten zweier aktiver Pfade.
3. Etwas kleinerer Arraywiderstand bei gleicher Verteilung der zwanzig Widerstände,
   nachdem die reale Spannungsreserve feststeht. Noch kein neuer Widerstandswert
   und keine Headänderung festgelegt.

Für den ersten Messvergleich bleibt das bestehende 15-Ohm-Array unverändert.
Die Vollleistungsentscheidung fällt vor einem produktiven neuen PCB.

## Abschalten und Fehlerfälle

DAC-Power-on-zero schützt nur beim Einschalten des DAC. Bei einem ESP32-Neustart
kann der weiterhin versorgte DAC den alten Sollwert halten. Auch ein I²C-Ausfall
setzt einen DAC nicht automatisch zurück.

Deshalb zusätzlich zum DAC eine unabhängige Freigabe vorsehen: vorhandener
HEATER_EN-GPIO, passiv nach GND gezogen, und eine Clamp-Schaltung, die ohne Freigabe
den Leistungstransistor unabhängig vom Opamp sicher sperrt. Sie muss auch bei
gesättigtem Opamp funktionieren; Dimensionierung gehört in den Schaltplan.
Für Abschalten bei CPU-Hänger/Busausfall ist ein Hardware-Timeout mit expliziten
Heartbeat-Flanken erforderlich; ein statischer HIGH-Pegel genügt nicht.
Ein Heartbeat darf nur nach erfolgreicher Steuerungsrunde und gültiger Ansteuerung
erneuert werden. Timeout-Schaltung und Versorgungsausfallverhalten sind noch offen,
nicht bereits implementiert. Kein schnelles automatisches Wiederanlaufen in Hiccup-
Betrieb: Fehler verriegeln und gezielt freigeben.

Bei offenem Head sättigt der Stromregler möglicherweise nach oben. Für Wiederanstecken
Sollwert null, Freigabe aus und geregelten Neustart vorsehen; Überschwingen messen.
Bei kurzgeschlossenem Array kann der Lineartransistor statt 0,51 W fast 2 W sehen.
Das verlangt unabhängigen Überstrom-/Temperaturschutz und einen nachgewiesenen
DC-SOA-Arbeitspunkt für die Abschaltzeit. Eine Sicherung ersetzt dies nicht.

## Layout und verbleibende Kopplung

Heizstromrücklauf und Timer-/SENSE-Masse räumlich trennen; kontrollierter gemeinsamer
Massepunkt am Versorgungseingang. Shunt als Kelvin-Messung führen. Keine Heizströme
über die Rückleitung der Messelektrode. DAC/I²C und Analogregelung entfernt von
SENSE und den zeitbestimmenden Widerständen; SENSE klein und kurz halten.
Transistor und Kühlfläche von Timer und Head thermisch abrücken.

Auch Gleichstrom kann über Leitungsabfälle, thermische Effekte und parasitäre
Kapazitäten die Frequenz verändern. Bei Low-Side-Regelung verändert sich das
Gleichpotential von HEATER- mit dem Sollwert. Damit bleibt eine statische kapazitive
Kopplung möglich; ruhige Leistung garantiert noch keine unveränderte Frequenz.
Alternativ High-Side-Regelung mit festem HEATER- prüfen, wenn der A/B-Vergleich
relevante Potentialkopplung zeigt. Die gemeinsame 5-V-Versorgung kann weiterhin
Schaltnetzteilrippel enthalten; der DAC beseitigt diesen nicht automatisch.

## Nachweis am Laboraufbau

1. Mit Ersatzlast 12 Ohm, mindestens 5 W starten. Nullzustand und Freigabe vor Headanschluss prüfen.
2. Strom, Arrayspannung, Transistor-VCE und Temperatur bei 100/200/300/350 mA messen.
3. Mit Oszilloskop Heizspannung differentiell und Shuntspannung messen: stationäres
   Rauschen/Rippel, DAC-Schreibimpulse, I²C-Verkehr und eventuelle Regelschwingungen.
   Zielwert erst aus gemessener Frequenzempfindlichkeit ableiten; keine unbelegte
   mV-Garantie. Oszilloskopmasse nicht an HEATER- anschließen und dadurch überbrücken.
4. Kleinsignal- und große Sollwertsprünge bei minimaler/maximaler Leitungslänge,
   Last-, Versorgungsspannungs- und Temperaturgrenzen prüfen. Kompensation des
   Opamp/Transistor-Regelkreises anhand Simulation und Messung bestimmen. Ein
   Sollwerttiefpass allein beweist keine Regelkreisstabilität.
5. Am unveränderten trockenen Head gleiche mittlere Heizleistung mit PWM und
   kontinuierlichem Strom vergleichen; Einschwingzeit, Temperatur und Luftbedingungen
   protokollieren. Zusätzlich konstante Direktversorgung als Referenz verwenden.
6. Reset, Versorgungsreihenfolge, I²C-Unterbrechung, offener Head, Wiederanstecken und
   strombegrenzt getesteter Lastkurzschluss. Freigabe-/Timeoutschaltung mitprüfen.

Regelung, Schutz und Messpunkte zuerst auf einem separaten Aufbau erproben.
Erst danach Schaltplan-/PCB-Revision und Firmwaretreiber. Kein Build oder Flash
im Rahmen dieses Entwurfs vorgenommen.

## Quellen

- Bestehende Anschluss- und Arraydaten: `/docs/site/sensors/rain-detector-controller/assembly.md`
  und `/docs/site/sensors/rain-detector-head/assembly.md` sowie zugehörige KiCad-Quellen.
- [TI DAC7571 Datenblatt](https://www.ti.com/lit/ds/symlink/dac7571.pdf):
  12 Bit, 3,3-V-Betrieb, Versorgung als Referenz, Power-on-zero, SOT-23-6.
- [TI OPA197 Datenblatt](https://www.ti.com/lit/ds/symlink/opa197.pdf):
  Versorgung, SOIC-8, Eingangsbereich, Offset und Ausgangsbelastbarkeit.
- [onsemi BD139 Datenblatt](https://www.onsemi.com/download/data-sheet/pdf/bd139-d.pdf):
  TO-126, DC-SOA, Stromverstärkung, Sättigung und thermische Daten.
- [Nexperia: MOSFETs im Linearbetrieb](https://www.nexperia.com/applications/interactive-app-notes/IAN50006_Power_MOSFETs_in_linear_mode):
  thermische Stabilität und DC-SOA statt ausschließlicher Betrachtung des RDS(on).
