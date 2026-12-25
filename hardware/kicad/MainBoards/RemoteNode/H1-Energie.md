# H1 · Stromversorgung des RemoteNode

Entwurfsstand ab ec2e212, in KiCad umgesetzt, elektrische Qualifikation ausstehend. [Anforderungen](../../../../docs/architecture/remote/RemotePowerManagement.md) · [Schaltplan](Power_USB.kicad_sch)

## Batteriehalter J4

Zwei gleiche, gleich geladene AA in Reihe. Kein Ladepfad, kein Mischen. J4.1 BAT+, J4.2 BAT−. Q2 (DMG2305UX) schützt vor umgekehrter Packpolarität. BAT liegt hinter Q2. Gesamte Packspannung erkennt keine einzelne schwache oder umgepolte Zelle.

| Gateway-Profil | Nennwert am Halter | Diagnose und Freigabe |
| --- | ---: | --- |
| AA_ALKALINE | 3,0 V | Frischen Satz am oberen Spannungsrand und gealterten Satz mit erhöhtem Innenwiderstand prüfen. Einbruch und Erholung bei Kälte messen. |
| AA_NIMH | 2,4 V | Extern geladene Paare. Flache Kennlinie und Zellstreuung berücksichtigen. Abschalten vor Zellumkehr, mit ungleichen Ladezuständen am Simulator prüfen. |
| AA_LIION_1V5 | 3,0 V | Nur geregelte Ausgänge. Freigabe für Reihenschaltung, Pulsstrom, Abschalten einer Zelle und Wiederanlauf modellbezogen prüfen. Ohne validiertes Warnsignal Restladung unbekannt. |

[Dracutum B0DYJYX36F](https://www.amazon.de/dp/B0DYJYX36F) ist ein Prüfmuster. 2 × 3600 mWh ergeben nominell 7,2 Wh. Nutzbare Ausgangsenergie, Ruhestrom, Reihenschaltung und Warnstufe sind unbelegt. Vor Bestätigung nur am Simulator nachbilden. Die Schutzfunktion darf nicht von einer korrekten Profilwahl abhängen.

## Versorgungsentwurf

```
J4 → Schutz → BAT → 3,3-V-Wandler → B3V3 → IN2 ┐
                                                        MUX → VDD_MCU
P1 → VBUS → U3 → VDD_USB ─────────────────→ IN1 ┘
                          └→ U1.36 VDDUSB mit C5
```

- VDD_MCU versorgt U1.1/9/24/48 und ist für das EEPROM in H5 vorgesehen. VDD_RADIO führt über die Messbrücke zu U2.9, ab H4 zum Carrier. Gemeinsame, beim Reset ausgeschaltete Versorgung VDD_SENSOR für J2.2 und J3.2. In H3 Pull-ups und Datenleitungen auf Rückspeisung prüfen.
- VDD_USB vor der Umschaltung abgreifen. PVM1 auf U1.36 zeigt die USB-Schiene an. Weder aktive Quelle noch USB-Datenverbindung daraus allein ableiten. Mux-Status separat auswerten. Kein automatischer Servicebetrieb.
### Dimensionierung

| Zweig | Ausführung und Nachweis |
| --- | --- |
| U4 | [LTC3530EMS#PBF](https://www.analog.com/media/en/technical-documentation/data-sheets/3530fb.pdf), MSOP-10 ohne Unterseitenpad. Auslegung nach TA01a und TA02. R11/R12 mit 1 MΩ und 576 kΩ ergeben 1,215 V × (1 + 1000/576) = 3,324 V nominal und 2,11 µA Teilerstrom. ADI zeigt 250 mA bei 1,8 V Eingang. Lastziel am Prototyp mit realem TX-Impuls prüfen. |
| L1, C13–C16 | [Coilcraft LPS4018-472MRC](https://www.coilcraft.com/en-us/products/power/shielded-inductors/ferrite-drum/lps/lps4018/lps4018-472/), 4,7 µH. Je zweimal 22 µF 10 V X7R am Ein- und Ausgang. Effektive Kapazität unter Spannung prüfen. Kurze Stromschleifen, FB und VC fern von SW1/SW2. |
| Takt und Burst | R25 = 33,2 kΩ für typisch 1 MHz. R26 = 100 kΩ für automatischen Burst-Betrieb bei kleiner Last (Eintritt ca. 88 mA, Austritt ca. 112 mA). C22 = 22 nF am BURST-Pin. Nach ADI S. 9 reichen bei angenommenen 150 µF Gesamtlastkapazität und 3,324 V rechnerisch 8,31 nF. |
| Regelkreis | R27 10 kΩ in Reihe mit C23 560 pF zwischen VC und FB. R28 15 kΩ in Reihe mit C24 33 pF parallel zu R11. C23/C24 als C0G. Die Kapazität hinter dem Mux variiert mit der Quellenwahl. Einschwingen, Stabilität, Ripple und Überschwingen bei Lastsprüngen mit und ohne zugeschaltete Systemlast messen. |
| U6 | [TPS3808G01DBVR](https://www.ti.com/lit/ds/symlink/tps3808.pdf), CT offen. R8/R9 = 442/100 kΩ, R24 = 4,42 MΩ positive Rückkopplung, R10 = 100 kΩ Pull-up für RUN, damit SHDN/SS bei Freigabe über 1,6 V liegt. Bei Unterspannung fließen dadurch bei 2 V rund 20 µA allein über R10. Mit 405 mV Referenz fällt die Freigabe bei etwa 2,04 V ab (442 kΩ parallel zu 4,52 MΩ als oberer Widerstand). Bei gesperrtem Wandler steigt sie bei rund 2,24 V wieder an (100 kΩ parallel zu 4,42 MΩ unten). Näherung ohne interne Hysterese, Ausgangsrestspannung und Leckströme. |
| U3 | [TPS7A2033PDBVR](https://www.ti.com/lit/ds/symlink/tps7a20.pdf), 3,3 V, 300 mA. C17/C18 je 4,7 µF. Bei 5,0 V und 200 mA entstehen 340 mW, bei 5,25 V 390 mW. Temperatur und zulässige USB-Last vor und nach Enumeration in H2 verifizieren. P1 als USB4105, CC1/2 je 5,1 kΩ. ESD-Schutz und Einschaltstromprüfung bleiben H2. |
| U5 | [TPS2116DRLR](https://www.ti.com/lit/ds/symlink/tps2116.pdf), H1:TPS2116_DRL8_HandSolder mit 0,40 mm zusätzlicher Padlänge nach außen. MODE an VIN1. PR1 über 187/100 kΩ ergibt 2,87 V nominal, ca. 2,64–3,10 V bei 0,92–1,08 V Referenz ohne Widerstandstoleranz und Eingangsleckstrom. Den unteren Umschaltpunkt mit der Mindestspannung des Funkmoduls abgleichen. R17 zieht ST auf VDD_MCU. Low bedeutet keine USB-Auswahl. Batteriepfad bleibt bei USB startbereit und verbraucht Ruhestrom. Rückstromsperre im Mux, keine USV-Zusage. |
| U7/U8 | [TPS22918DBVR](https://www.ti.com/lit/ds/symlink/tps22918.pdf) im SOT-23-6-Handlötgehäuse mit aktiver Entladung, CT (Pin 4) offen für Standardanstiegszeit, je 470 kΩ Pulldown. U7 schaltet den Messteiler. U8 versorgt J2/J3 gemeinsam mit C21 (1 µF). In H3 Gesamtlast und Einschaltstrom beider Anschlüsse prüfen. Die I²C-Leitungen bleiben bis H3 gemeinsam. JP1/JP2 können ausgeschaltete Sensoren über Pull-ups speisen. |
| Funk | R18 0 Ω als Messbrücke zu VDD_RADIO. Vorhandene Stützung am Funkblatt bleibt bis H4 erhalten. |

Die gemeinsame Abschaltgrenze ist konservativ gewählt. Sie schränkt besonders bei Alkaline die nutzbare Restenergie ein. Bei NiMH ist ein Start unterhalb von etwa 2,24 V nicht vorgesehen. Die Schaltung schützt keine Einzelzelle und zieht auch nach Abschaltung Strom. Entladene Sätze zeitnah entnehmen. Die Profile bestimmen die spätere Vorwarnung, die Hardwaregrenze bleibt gleich.

## MCU-Zuordnung

| U1 | Signal | Zweck |
| --- | --- | --- |
| PA0 / 10 | BAT_ADC | BAT/2 |
| PA1 / 11 | BAT_EN | U7 einschalten |
| PA2 / 12 | SENSOR_EN | U8 für beide Anschlüsse einschalten, PA3 bleibt frei |
| PC13 / 2 | USB_SEL | U5.8, Auswahl von VIN1 |

## Messpfad und Lastgrenzen

U7 führt BAT über 100 kΩ / 100 kΩ auf 10 nF am ADC. Q2 trägt zum gemessenen Spannungseinbruch bei. Bei 3,4 V entstehen 1,7 V am ADC und 17 µA Teilerstrom während der Messung. 50 kΩ × 10 nF ergeben 0,5 ms Zeitkonstante. Mindestens 5 ms vor der ersten Probe einschalten. ADC-Erfassungszeit, Leckstrom und Rückspeisung bei stromlosem U1 prüfen. Schnelle Minima zusätzlich am Oszilloskop aufnehmen.

Gleichen Sensorzustand vor und während TX halten. ADC mit Referenz korrigieren, Vorwert, TX-Minimum und Differenz erfassen. Bei USB-Vorrang oder Quellenwechsel den Vergleich als ungültig markieren. Ein stabiler Wert bei geregelten Zellen belegt keine Restkapazität.

Als vorläufigen Lasttest 200 mA auf 3,3 V ansetzen. Bei 2,1 V Wandlereingang und angenommenen 80 % Wirkungsgrad sind 393 mA Eingangsstrom erforderlich. Tatsächliches TX-Profil einschließlich Anlauf und Sensoren messen. Strombegrenzung, Induktorsättigung und Puffer unter Last verifizieren. 2,1 V ist ein Rechenpunkt, keine Entladeschwelle.

## Ruhestrom nach dem Wandlerwechsel

U4 benötigt im Burst-Schlaf typisch 40 µA gegenüber 11 µA beim bisherigen TPS63802 unter jeweiligen Datenblattbedingungen. 29 µA dauerhaft am Halter entsprächen 254 mAh pro Jahr. Dieser Vergleich ist keine Messung. Auch Rückkopplung, U6, ST-Pull-up und die zwei abgeschalteten TPS22918 (typisch je 0,5 µA am jeweiligen Eingang) berücksichtigen. Bei USB bleibt U4 aktiv. Die Laufzeitberechnung muss mit dem am Halter gemessenen Strom aktualisiert werden.

## Abnahme vor Serienfreigabe

1. Kaltstart, langsame Entladung, TX-Sprung und Erholung je Profil simulieren. Unterspannungsschutz mit Hysterese auf Neustartschleifen prüfen. Bei geregelten Akkus zusätzlich harten Spannungsausfall während EEPROM-Schreiben testen.
2. USB allein, Batterie allein, beide Quellen und Wechsel unter TX prüfen. J4, VBUS, VDDUSB und VDD_MCU gleichzeitig beobachten. Rückströme in beide Eingänge messen und gegen garantierte Sperrwerte prüfen. Keine Ladefunktion. Unterbrechungsfreiheit ist kein Abnahmekriterium.
3. Energie am J4 über vollständige Zyklen mit Sleep, Sensoren, RX, TX und Wiederholungen integrieren. 150 µA × 8760 h = 1314 mAh. Bei konstanten 3,0 V sind das 3,942 Wh pro Jahr. Bei variabler Spannung U × I zeitlich integrieren. Wandlungsverluste hinter J4 sind darin enthalten.
4. Je Profil nutzbare Energie bei Temperatur und Last bestimmen. Für geregelte Akkus auch Lager- und Langzeittest mit Vergleichspaar durchführen. Der interne Verbrauch ist am J4 unsichtbar. Zwölf Monate erst nach Nachweis inklusive Reserve freigeben.
5. H6 wiederholt ERC und Netzvergleich. H1 mit KiCad 10.0.5 reduziert 45 Fehler und 6 Warnungen auf 20 offene U1-Pins ohne Warnungen. Keine offenen Versorgungspins. XML-Netzlisten vor und nach Wandlerwechsel verglichen. U7/U8 haben an Pin 4 jeweils CT statt NC. Pin- und Padnummern aller Bauteile des Power_USB-Blatts abgeglichen. Mechanik und Layout folgen in H7.
