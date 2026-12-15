---
title: EnvNode Sense Uno S3 0.1 – Aufbau und elektrische Prüfung
pdf:
  id: sense-uno-s3-0.1
  title: EnvNode Sense Uno S3
  subtitle: Aufbau und elektrische Prüfung
  hardware_revision: '0.1'
  document_version: '1.0'
  document_date: '2026-12-15'
  source_document_date: '2026-12-15'
  status: CAD-Stand dokumentiert, physische Abnahme offen
---

# EnvNode Sense Uno S3 0.1 – Aufbau und elektrische Prüfung

Diese Anleitung gilt für **EnvNode Sense Uno S3 0.1** (Bausatz **ENK-00064**, Leerplatine **ENP-00210**). Vergleiche vor dem Löten den Revisionsaufdruck mit der Stückliste.

!!! warning "Vor der ersten Messung"
    Trenne USB und externe Versorgung. Lass J6 und J7 offen und den Sockel U3 leer. TP1 ist ein Diodenprüfanschluss. Ein Reset-Taster gehört ausschließlich an RST1.

[Anleitung als PDF](../../assets/downloads/EnvNode_Sense_Uno_S3_Rev0.1_Anleitung.pdf){ .md-button }

## Platine erkennen

![EnvNode Sense Uno S3 0.1, Vorderseite](../../assets/board-views/sense-uno-s3-0.1/3d-front.png){ .hero-board-view }

Orientiere die Platine mit RST1 links oben. TP1 sitzt links unten. Der Bestückungsplan zeigt die Lötflächen auch dort, wo im 3D-Bild ein Bauteilmodell fehlt.

| Position | Baugruppe | Vor dem Löten prüfen |
| --- | --- | --- |
| U3 | ESP32-S3 | 2 × 22 Kontakte, 22,86 mm Reihenabstand |
| U2 | EEPROM | Punkt an Pin 1 |
| U1 | ORing Power 0.3 | Alle fünf Randkontakte |
| J5 (A) | Modulanschluss | Markierung für Pin 1 |
| J6 / J7 | Versorgungsbrücken | Beide zunächst offen |

Bestücke und prüfe [ORing Power 0.3](../oring-power/bringup-0.3.md) separat. Das DevKit wird für die Funktionsprüfung benötigt und gehört nicht zum Bausatz.

!!! warning "Passprobe vor dem Löten"
    Für die Samtec CES-122-01-S-S sind 0,81 mm Bohrdurchmesser empfohlen. Das Layout hat 0,80 mm. Die mechanische Passprobe steht aus. Setze beide Leisten ohne Druck ein und brich bei Widerstand ab.

## 1. Baugruppen und Teile

| Ref. | Anz. | Wert / Funktion | EnvNode-Part | Footprint / Hinweis |
| --- | --- | --- | --- | --- |
| PCB | 1 | EnvNode Sense Uno S3 | ENP-00210 | Rev. 0.1 |
| U1 | 1 | ORing Power 0.3 | ENK-00061 | Geprüftes Modul |
| C1, C3 | 2 | 100 nF | ENP-00006 | 1206 |
| D1, D2 | 2 | 1N4148W | ENP-00033 | SOD-123, Padlage prüfen |
| U2 | 1 | 24LC32 | ENP-00102 | SOIC-8 |
| R1–R4 | 4 | 4,7 kΩ | ENP-00005 | I²C-Pull-ups |
| R5 | 1 | 10 kΩ | ENP-00094 | CS_A |
| J1–J4, J6, J7 | 12 | Stiftkontakte | ENP-00145 | 6 × 1×2, 2,54 mm |
| J1–J4, J6, J7 | 6 | Jumperkappen | ENP-00101 | Lose bereitlegen |
| J5 | 1 | Modulbuchse | ENP-00109 | 2×7 |
| I2C0_1–4, I2C1_1–4 | 8 | JST-SH | ENP-00122 | Qwiic, 4-polig |
| ADC1–4, GPIO1–6 | 10 | JST-PH | ENP-00025 | 4-polig |
| RST1 | 1 | Reset | ENP-00132 | JST-PH, 2-polig |
| TP1 | 1 | Diodentest | ENP-00012 | B2B-PH-K |
| U3 | 2 | Sockelleiste | ENP-00211 | 1×22, Samtec CES |

Die zwölf Stiftkontakte ergeben sechs zweipolige Leisten. Stecke die Kappen erst nach der Prüfung ohne Versorgung.

### Teile vorbereiten

Lege die beiden Sockelleisten parallel in U3 ein. Prüfe vor dem Löten den Sitz mit dem spannungsfreien DevKit und nimm es wieder ab. Kontrolliere bei D1 und D2, dass beide Anschlüsse auf den Lötflächen des D_1206-Footprints aufliegen.

## 2. Bestückungsplan

![EnvNode Sense Uno S3 0.1, Bestückungsdruck und Lötflächen von vorne](../../assets/board-views/sense-uno-s3-0.1/assembly-front.png){ .assembly-plan }

Alle Bauteile sitzen auf der Vorderseite. Vergleiche vor dem Löten die Markierungen für Pin 1 und die Polarität mit dem Plan.

Suche zuerst U2, die Kathodenmarkierungen von D1 und D2 sowie die fünf Anschlüsse von U1. Die Anschlüsse RST1 und TP1 sind mechanisch verwechselbar.

## 3. Orientierung und Lötreihenfolge

1. **Widerstände und Kondensatoren.** Trenne die 4,7-kΩ-Widerstände der Busse von den 10-kΩ-Widerständen für Chip Select. C1 gehört an +5V, C3 an +3V3_SYS.
2. **EEPROM und Dioden.** Richte Punkt oder Kerbe des 24LC32 an Pin 1 von U2 aus. Die Kathodenringe von D1 und D2 zeigen jeweils zum Kathodenpad. Prüfe mit der Lupe auf Brücken.
3. **JST-SH.** Fixiere zuerst eine Haltelasche. Kontrolliere die vier feinen Kontakte und die Steckrichtung, bevor du den Anschluss vollständig verlötest.
4. **Versorgungsmodul.** Lege ORing Power 0.3 flach auf U1. Richte alle fünf Halblöcher aus. Fixiere zwei gegenüberliegende Kontakte und verlöte nach der Sichtprüfung alle fünf.
5. **Steckverbinder.** Setze die JST-PH-Buchsen und die sechs Stiftleisten ein. Richte die Modulbuchsen an der Markierung für Pin 1 aus. Halte den Steckraum für die Kabel frei.
6. **DevKit-Sockel.** Fixiere an beiden Leisten je einen äußeren Pin. Prüfe Parallelität und senkrechten Sitz. Löte die übrigen Pins erst, wenn das DevKit ohne Verspannung passt.

### Kontrolle vor der Messung

Nimm das DevKit wieder heraus. Lass Module, Sensoren und Jumperkappen abgezogen. Kontrolliere die Sockelreihen von unten auf Lötbrücken und kalte Lötstellen. Prüfe am ORing besonders den mittleren Kontakt 5 für die Systemspannung.

## 4. Anschlüsse und Pinbelegung

Die Nummerierung beginnt an der Markierung für Pin 1. Prüfe bei konfektionierten Kabeln die Belegung am Stecker.

| Anschluss | Pin 1 | Pin 2 | Pin 3 | Pin 4 |
| --- | --- | --- | --- | --- |
| Qwiic | GND | +3V3_SYS | SDA | SCL |
| ADC / GPIO | GND | +5V | Signal | +3V3_SYS |
| RST1 | GND | EN | – | – |
| TP1 | D1 Kathode | D2 Kathode | – | – |

!!! warning "Signalpegel beachten"
    Pin 2 der vierpoligen JST-PH-Buchsen führt 5 V. Halte diese Spannung von den Signaleingängen an Pin 3 fern.

### Modulslot · J5 (A)

| Pins | Ungerader Pin | Gerader Pin |
| --- | --- | --- |
| 1 / 2 | GND | +3V3_SYS |
| 3 / 4 | EEPROM_A0 | +5V |
| 5 / 6 | SDA0 | SCL0 |
| 7 / 8 | SDA1 | SCL1 |
| 9 / 10 | AUX_GPIO1 | AUX_GPIO2 |
| 11 / 12 | MOSI | MISO |
| 13 / 14 | SCK | CS |

Am Mainboard-EEPROM liegen A0 bis A2 und WP auf GND. Die 7-Bit-Adresse ist **0x50**. Bei passender Modulbeschaltung ergibt sich für Slot A mit A0 an GND **0x52**.

## 5. GPIO-Zuordnung und Jumper

Die Zahlen in der rechten Spalte sind GPIO-Nummern des ESP32-S3. Die Reihenfolge entspricht den Signalnamen links.

| Schnittstelle | Signale | GPIO |
| --- | --- | --- |
| I²C0 | SDA / SCL | 14 / 15 |
| I²C1 | SDA / SCL | 16 / 17 |
| SPI | MOSI / MISO / SCK | 11 / 13 / 12 |
| Slot A | AUX1 / AUX2 / CS | 5 / 8 / 10 |
| ADC | ADC1 bis ADC4 | 6 / 7 / 1 / 2 |
| GPIO | GPIO1 bis GPIO3 | 4 / 21 / 39 |
| GPIO | GPIO4 bis GPIO6 | 40 / 9 / 18 |

### Brücken spannungsfrei setzen

| Jumper | Funktion | Wann schließen? |
| --- | --- | --- |
| J1 / J2 | I²C0, SCL / SDA | Wenn die Pull-ups für Bus 0 benötigt werden |
| J3 / J4 | I²C1, SCL / SDA | Wenn die Pull-ups für Bus 1 benötigt werden |
| J6 | +5V | Nach getrennter Prüfung des Moduls |
| J7 | +3V3_SYS | Nach getrennter Prüfung des Moduls |

An J6 und J7 liegt Pin 1 am ORing-Modul, Pin 2 am Mainboard. Für den normalen Betrieb werden beide Brücken geschlossen. Berücksichtige die Pull-ups der angeschlossenen Sensoren. Mehrere parallel geschaltete Widerstände verkleinern den Gesamtwiderstand.

R5 hält CS_A beim Start auf High. Prüfe vor dem ersten SPI-Zugriff, dass die Firmware die oben angegebenen Pins verwendet.

## 6. Prüfungen ohne Versorgung

Trenne USB und J1 am ORing. Prüfe auf Spannungsfreiheit. Alle sechs Brücken bleiben offen.

| Messstrecke | Erwartung |
| --- | --- |
| U1.1 zu RST1.1 | Masseverbindung |
| U1.2 zu J6.1 | Durchgang auf der 5-V-Modulseite |
| U1.5 zu J7.1 | Durchgang auf der Systemseite des Moduls |
| J6.2 zu ADC1.2 | 5-V-Leitung des Mainboards |
| J7.2 zu ADC1.4 | Systemspannung des Mainboards |
| J6 und J7, jeweils 1 gegen 2 | Keine direkte Lötbrücke |
| Beide Versorgungsschienen gegen GND | Kein bleibender Kurzschluss |

### TP1 und RST1 unterscheiden

RST1 liegt links oben. Ein externer Taster verbindet EN kurz mit Masse. Prüfe die Leitung von RST1.2 bis EN am leeren Sockel U3.

TP1 liegt links unten. Verwende den Diodentest des Multimeters. Speise an TP1 keine Versorgung ein und setze dort keine Kurzschlussbrücke.

| Diode | Rote Prüfspitze | Schwarze Prüfspitze |
| --- | --- | --- |
| D1 | GND | TP1.1 |
| D2 | +3V3_SYS am Mainboard | TP1.2 |

Prüfe beide Richtungen. Bei fehlendem Durchlass kontrolliere zuerst die Polung. Bei einem dauerhaften Kurzschluss prüfe die Lötstellen und Kabelbelegung.

## 7. Elektrische Erstprüfung

!!! warning "Nur eine Quelle anschließen"
    Lass USB bei externer Einspeisung abgezogen. Schalte bei starker Erwärmung, unerwarteter Strombegrenzung oder falscher Spannung sofort ab.

### Modul vom Mainboard getrennt prüfen

1. Lass J6 und J7 offen. Verbinde das ausgeschaltete, strombegrenzte 5-V-Netzteil mit J1 am ORing-Modul. Pin 1 ist GND, Pin 2 ist +5V.
2. Schalte ein. Miss gegen U1.1 an J6.1 etwa 5 V und an U1.4 etwa 3,3 V.
3. Vergleiche J7.1 mit U1.4. Die Differenz entspricht der lastabhängigen Durchlassspannung von D1 auf dem ORing-Modul.
4. Schalte aus und warte bis zur Spannungsfreiheit.

### Mainboard zuschalten

Schließe J6 und J7. Lass das DevKit und die Module noch abgezogen. Schalte erneut ein. Miss an ADC1 zwischen Pin 1 und Pin 2 die 5-V-Schiene und zwischen Pin 1 und Pin 4 die Systemspannung. Vergleiche beide Werte mit der jeweiligen Modulseite.

Fehlt nur eine Spannung, prüfe zuerst die zugehörige Jumperkappe und die Lötstellen an beiden Stiften. Schalte vor jeder Änderung ab.

### DevKit einsetzen

Prüfe am Sockel U3 die Lage von GND, 5 V, 3V3 und EN gegen die Beschriftung des DevKits. Setze es spannungsfrei ein. Kontrolliere beide Reihen auf Versatz. Prüfe nach dem Einschalten erneut die Versorgung und löse einen Reset über RST1 aus.

## 8. Bus- und Modulprüfung

Verwende ein für den ESP32-S3 und diese Pinbelegung geprüftes Testprogramm. Die Pinbelegung des klassischen Sense Uno weicht ab.

1. **I²C0.** Prüfe die Pull-ups und scanne den Bus zunächst ohne Module. Das EEPROM U2 sollte unter 0x50 antworten. Lies die Kennung aus, ohne den Speicher zu überschreiben.
2. **I²C1.** Schließe bei ausgeschalteter Versorgung einen bekannten Sensor an. Prüfe seine Adresse auf dem zweiten Bus und lies einen Messwert.
3. **ADC.** Prüfe die Eingänge einzeln mit einer bekannten, für den Eingang zulässigen Prüfspannung gegen GND. Protokolliere Kanal und Messwert.
4. **SPI.** Setze ein geprüftes Modul spannungsfrei in Slot A ein. Prüfe zuerst die Versorgung, dann die Moduladresse und zuletzt die Kommunikation über CS_A.
5. **GPIO.** Prüfe GPIO1 bis GPIO6 einzeln an Pin 3 der jeweiligen Buchse. Vergleiche bei jedem Pegelwechsel den logischen Anschluss mit der GPIO-Nummer in Kapitel 5.

### Wenn ein Gerät fehlt

| Beobachtung | Zuerst prüfen |
| --- | --- |
| 0x50 fehlt | Versorgung am EEPROM, Pin 1, SDA0 und SCL0 |
| Ein Bus bleibt auf Low | Verbraucher abziehen, Leitung gegen Masse prüfen |
| SPI bleibt stumm | Pin 1 am Slot, CS-Ruhepegel und Pinbelegung |
| Reset ohne Wirkung | RST1 und TP1 auf Verwechslung prüfen |


## 9. Messprotokoll

**EnvNode Sense Uno S3 0.1 · ENK-00064 · ENP-00210**

| Prüfling | Eintrag |
| --- | --- |
| Seriennummer / Charge | |
| Datum und Prüfer | |
| Netzteil und Stromgrenze | |
| Messgerät / Prüfaufbau | |

| Prüfpunkt | Soll / Vergleich | Ist / Befund |
| --- | --- | --- |
| J6.1 / J6.2 | 5 V bei geschlossener Brücke |  |
| J7.1 / J7.2 | Systemspannung beidseits gleich |  |
| D1 / D2 an TP1 | Durchlassrichtung geprüft |  |
| RST1 | Neustart |  |
| I²C0 / I²C1 | 0x50 / Prüfsensor |  |
| Slot A | SPI und Modulkennung |  |
| ADC und GPIO | Kanalzuordnung geprüft |  |

### Abschluss

- [ ] Sichtprüfung und Polung kontrolliert
- [ ] Messwerte und Abweichungen dokumentiert
- [ ] Nacharbeit abgeschlossen und betroffene Prüfungen wiederholt

**Ergebnis** □ bestanden □ Nacharbeit □ gesperrt

**Bemerkungen** ____________________________________________

**Unterschrift** _____________________________________________

Die Anleitung beschreibt den CAD-Stand. Die physische Abnahme steht aus.
