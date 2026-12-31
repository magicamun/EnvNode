# AnalogHydroPressure – Fertigungsstand 0.9

**30.12.2026 · Matching und Platzierung bei JLCPCB bestätigt. Keine Serienfreigabe.**

U1 und C1 liegen auf der Vorderseite. R3 und R6 bilden zusammen den oberen
Feedbackzweig des LM2577 mit 18,499 kΩ (Rev. 0.8 hatte 18,500 kΩ).
R7 ist für die thermische Qualifikation der Prüflast vorgesehen.

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | Rev. 0.9, Variante mit SMD-Vorbestückung. PCB- und Kit-IPN noch offen. ENP-00195 und ENA-00018 gehören zu Rev. 0.8. |
| Upload | [AnalogHydroPressure_0.9.zip](AnalogHydroPressure_0.9.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) gemeinsam verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 38 × 64 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Schwarz gemäß [Farbkonvention](../../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Sonderoptionen | Castellated Holes = No. Einzelplatine hochladen. Nutzen, Fertigungsränder und Lieferform im Angebot prüfen. |
| Bestückung | Nur Vorderseite (Top), 21 Positionen, 18 Artikel einschließlich der Prüfmuster U3 und R7 |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktiv. Manuelle Winkel- und Positionskorrektur nur für U3 (Slkor C5122561). |

## Auswahl für die Vorbestückung

| Referenz | IPN | Hersteller und MPN | LCSC Part # |
| --- | --- | --- | --- |
| C1, C3, C5 | ENP-00006 | KEMET C1206C104K1RACTU | [C141183](https://www.lcsc.com/product-detail/C141183.html) |
| C2, C9 | ENP-00028 | Kyocera 12065C105JAT2A | [C597503](https://www.lcsc.com/product-detail/C597503.html) |
| C6 | ENP-00007 | Samsung Electro-Mechanics CL31B106KAHNNNE | [C14860](https://www.lcsc.com/product-detail/C14860.html) |
| C8 | ENP-00193 | FH 1206CG102J500NT | [C1885](https://www.lcsc.com/product-detail/C1885.html) |
| D1 | ENP-00029 | Nexperia BAT54S,215 | [C47546](https://www.lcsc.com/product-detail/C47546.html) |
| D2 | ENP-00106 | Diodes Incorporated B260S1F-7 | [C5272863](https://www.lcsc.com/product-detail/C5272863.html) |
| L1 | ENP-00186 | Bourns SRR1260-221K | [C1329361](https://www.lcsc.com/product-detail/C1329361.html) |
| R2 | ENP-00005 | Vishay CRCW12064K70FKEA | [C242482](https://www.lcsc.com/product-detail/C242482.html) |
| R3 | ENP-00249 | UNI-ROYAL 1206W4F1802T5E | [C17921](https://www.lcsc.com/product-detail/C17921.html) |
| R4 | ENP-00036 | Vishay CRCW12061K00FKEA | [C844942](https://www.lcsc.com/product-detail/C844942.html) |
| R5 | ENP-00189 | Yageo RC1206FR-07470RL | [C114945](https://www.lcsc.com/product-detail/C114945.html) |
| R6 | ENP-00250 | UNI-ROYAL 1206W4F4990T5E | [C18016](https://www.lcsc.com/product-detail/C18016.html) |
| R7 | ENP-00190 | Vishay CRCW12061K20FKEAHP | [C2078739](https://www.lcsc.com/product-detail/C2078739.html) |
| R8 | ENP-00016 | Yageo RT1206BRD07100KL | [C728669](https://www.lcsc.com/product-detail/C728669.html) |
| U1 | ENP-00102 | Microchip Technology 24LC32AT-I/SN | [C615715](https://www.lcsc.com/product-detail/C615715.html) |
| U2 | ENP-00027 | Texas Instruments ADS1115IDGSR | [C37593](https://www.lcsc.com/product-detail/C37593.html) |
| U3 | ENP-00194 | Slkor LM2577S-ADJ | [C5122561](https://www.lcsc.com/product-detail/C5122561.html) |
| U4 | ENP-00185 | Texas Instruments TPS22918DBVR | [C131941](https://www.lcsc.com/product-detail/C131941.html) |

**U3 ist nur für die Musterqualifikation vorgesehen.** Der Slkor LM2577S-ADJ
(C5122561) ist bei ENP-00194 als Kandidat mit inaktivem Lieferantenartikel
hinterlegt. Die TI-Varianten bleiben aktiv. Als Referenz für die Bestückung
dient der TI LM2577SX-ADJ/NOPB (C17117).

Die Anschlusslegende auf Seite 18 des [Slkor-Datenblatts](https://datasheet.lcsc.com/datasheet/pdf/3f85c95e3a7c4cafba59d278f8648a29.pdf?productCode=C5122561)
widerspricht der Pinbelegung auf den Seiten 2 und 6. Vor dem Einschalten die
Pinbelegung am Muster oder durch Herstellerbestätigung klären. Erwartet
werden COMP, FB, GND, SW und VIN an Pin 1 bis 5 sowie GND an der Metalllasche.
Lötstellen und Kontakt der Kühlfläche prüfen.

Mit TI vergleichen und die Ergebnisse vor Freigabe dokumentieren. Beim
Kaltstart und Wiedereinschalten die 5-V- und 3,3-V-Schienen, den Spitzenstrom
durch L1 und den Hochlauf auf 24 V erfassen. Bei 4 und 20 mA sowie bei
Lastwechseln Restwelligkeit, Überschwingen, Temperatur und ADC-Rauschen prüfen.
Die Kompensation mit R5 und C6 bleibt für den Vergleich unverändert.

**R7 ist nur ein Qualifikationskandidat.** Der Vishay mit 0,75 W ist in
InvenTree als inaktiver Lieferantenartikel gekennzeichnet. Die Zuordnung zu
ENP-00190 gilt für diesen Versuch. Die bisherige 1-W-Spezifikation und die
Freigabe des KOA bleiben unverändert. Vor regulärem Einsatz thermisch prüfen.

C141183 kann bei JLCPCB unter dem KEMET-Alias C1206C104K1RAC7800 erscheinen.
Bei L1 die Auflage auf beiden verlängerten Handlötpads und den Bestand für
das konkrete Los prüfen. Bei U2 auf das DGS-Gehäuse mit 0,5 mm Raster achten.

## Kundenmontage und Ausschlüsse

Alle zehn THT-Positionen sind für den Export als DNP markiert. H2 ist
eine Montagebohrung und gehört weder in die BOM noch in die Positionsdatei.

| Referenz | IPN | Montage |
| --- | --- | --- |
| R1 | ENP-00032 | Präzisionsshunt 150 Ω, 0,1 %, 0,25 W, maximal 25 ppm/K |
| C4 | ENP-00191 | 47 µF Low ESR, mindestens 16 V, Panasonic EEU-FR1H470 mit 50 V. Polarität beachten. |
| C7 | ENP-00192 | 100 µF, 50 V, Low ESR. Polarität beachten. |
| J1, J2, J7 | ENP-00145 | Aus SL40G1B zweimal 1×3 und einmal 1×2 zuschneiden, acht Kontaktpositionen insgesamt |
| J3 | ENP-00059 | Modulstecker 2×7 auf der Rückseite |
| J4 | ENP-00012 | JST-PH, zweipolig, Sondenanschluss |
| J5, J6 | ENP-00108 | J5 optional einmal 1×4. J6 aus zwei Leisten 1×4 aufbauen. |

Für J1 und J2 denselben Bus wählen. Auf J6 genau eine Adresse stecken.
Drei Jumperkappen ENP-00101 vorsehen, für den Test an J7 ggf. eine vierte.
J7 im Sondenbetrieb offen lassen.

## Orientierung in der Vorschau

Draufsicht auf Top mit J3 am oberen Platinenrand. Die Richtungen beziehen
sich auf die Pads der Leiterplatte. Die CPL-Winkel enthalten die automatischen
Korrekturen des Toolkits.

| Ref. | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | ---: | --- |
| U1 | keiner | 270° | Pin 1 links oben, C1 oberhalb |
| U2 | keiner | 0° | Pin 1 links unten, ADDR |
| U3 | 270° | 270° | Pin 1 links oben, fünf Anschlüsse links, GND-Tab rechts mit vier Pastenfenstern |
| U4 | keiner | 90° | Pin 1 rechts oben, +5 V |
| D1 | keiner | 270° | Pin 1 links unten, GND. Einzelanschluss oben an AIN0 |
| D2 | keiner | 0° | Kathodenstreifen links an Pad 1, +24 V |
| L1 | keiner | 180° | Ungepolt, beide Anschlüsse mittig auf den Pads |

### U3 mit Slkor C5122561 erneut exportieren

Am Symbol im Boost-Schaltplan und am Footprint von U3 sind zwei
ausgeblendete Felder gespeichert. Das JLCPCB Fabrication Toolkit liest
beim Export die Felder des PCB-Footprints. `FT Position Offset` mit
`-3.0,0` verschiebt den Bestückungspunkt um 3 mm nach links.
`FT Rotation Offset` mit `270` dreht die Platzierung um 90° im
Uhrzeigersinn. Pads und Leiterbahnen bleiben unverändert.

Beim Export die automatische Korrektur für die übrigen Positionen aktiviert
lassen und DNP ausschließen. Die geprüfte Zeile in `positions.csv` lautet

```csv
U3,145.154,-70.85,270.0,top
```

Die Korrekturen bei JLCPCB kein zweites Mal anwenden. Bei Rückkehr zu
TI C17117 beide Offsets im Schaltplan entfernen, das PCB aktualisieren
und die neue Vorschau prüfen.

## Preisreferenz

JLCPCB-Angebot vom 30.12.2026 nach Auswahl des Slkor für U3. Der Preis
bezieht sich auf die einseitig vorbestückte Platine. Kundenmontage und
lose THT-Teile sind separat zu kalkulieren.

| Losgröße | Gesamtpreis | Preis je Platine |
| ---: | ---: | ---: |
| 20 | 193,00 € | 9,65 € |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| Layout | Optische Prüfung durch den Entwickler erfolgt. Zusätzliches GND-Via bei X 122,49 mm und Y 56,91 mm im Exportstand enthalten. |
| ERC | Keine Fehler. Fünf Einzelpin-Labels am Modulstecker und fünf gleichnamige lokale und globale Labels wie im Ausgangsstand. |
| DRC und Schaltplanabgleich | Nach Zonenfüllung keine Verstöße, offenen Verbindungen oder Footprint-Abweichungen. |
| Gerber und Excellon | ZIP geprüft, 55 metallisierte Bohrungen und eine nicht metallisierte Bohrung. 68 Pastenöffnungen oben, keine unten. |
| BOM und CPL | Identische Referenzmengen, 21 Top-Platzierungen. Werte und LCSC-Nummern gegen KiCad geprüft. |
| JLCPCB | Matching und Platzierung bestätigt. U3 sitzt nach der Winkel- und X-Korrektur in der Vorschau korrekt. Ein erneuter Toolkit-Export ergab bytegleiche BOM und CPL. |
| Fertigung und Funktion | Passprobe, EEPROM, ADC und Boost offen. Für die Board Identity 0.9 zuerst Firmwareprofil und Boost-Test ergänzen. Der aktuelle BoostTestController akzeptiert nur 0.6 und 0.8. Aufbauanleitung für 0.9 noch ausstehend. |

Für die Lastprüfung die Sonde abziehen und J7 nur stromlos bei entladenem
Ausgang umstecken. Zunächst die Ausgangsspannung bei offenem J7 prüfen.
Danach mit gebrücktem J7 zwei 30-Sekunden-Zyklen durchführen. Spannung und
Temperatur an R7 dokumentieren (bei 24 V etwa 0,48 W). Bei Überspannung
oder rascher Erwärmung abbrechen. Vor dem Sondenbetrieb J7 wieder stromlos
öffnen. Dieser Test ergibt keine Dauerlastfreigabe.
