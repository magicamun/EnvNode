---
title: AnalogHydroPressure 0.6 - Bestückung und Inbetriebnahme
pdf:
  id: analog-0.6
  title: AnalogHydroPressure
  subtitle: Bestückungs- und Bring-up-Anleitung
  hardware_revision: '0.6'
  document_version: '1.2'
  document_date: '2026-11-05'
  source_document_date: '2026-11-05'
  status: ADC und Boost-Leerlauf geprüft - Lasttest und Kalibrierung offen
---

# AnalogHydroPressure 0.6 - Bestückung und Inbetriebnahme

FullSize-Modul für Zweileiter-Drucksonden mit 4–20 mA, lokaler 24-V-Versorgung und ADS1115. Revision 0.6 ersetzt Lötjumper durch steckbare Bus-/Adressjumper und verwendet die Bourns-Spule SDR1005-R68ML sowie einen THT-Präzisionsshunt.

**Dokumentstand: 5. November 2026.** Am aufgebauten Modul sind ADC-Kommunikation, Bus-/Adresswahl, Boost-Leerlauf und Abschaltung bestätigt. Lastverhalten, Messgenauigkeit und Sondenkalibrierung sind noch offen; siehe Messprotokoll.

[Anleitung als PDF](../../assets/downloads/AnalogHydroPressure_Rev0.6_Anleitung.pdf){ .md-button }
[Alte Revisionen](old-revisions.md){ .md-button }

## 3D-Ansicht

![analog-0.6: 3D-Vorderseite](../../assets/images/analog-0.6/top.png){ .hero-paired-view }
![analog-0.6: 3D-Rückseite](../../assets/images/analog-0.6/bottom.png){ .hero-paired-view }

Vorderseite (F.Cu) und bestückte Rückseite (B.Cu). Nicht hinterlegte 3D-Modelle bleiben ausgespart. Die Bestückungspläne folgen im Abschnitt zur Bestückungsübersicht.

## 1. Teile und Vorbereitung

| Ref. | Anz. | Wert / Funktion | Artikel | Gehäuse / Hinweis |
| --- | --- | --- | --- | --- |
| C1, C3, C5 | 3 | 100 nF | ENP-00006 | 1206 |
| C2 | 1 | 1 µF | ENP-00028 | 1206 |
| C6 | 1 | 1 µF, mindestens 10 V | ENP-00028 | 1206, INTVCC |
| C4 | 1 | 4,7 µF, mindestens 10 V | ENP-00067 | 1206, 5-V-Eingang |
| C7 | 1 | 4,7 µF, 50 V | ENP-00068 | 1210, Boost-Ausgang |
| D1 | 1 | BAT54S | ENP-00029 | SOT-23, ADC-Begrenzung |
| D2 | 1 | Diodes Incorporated B260S1F-7; Schottky, 60 V / 2 A | ENP-00106 | SOD-123F; Gehäuseaufdruck B26; Kathode an Pad 1 / +24V |
| L1 | 1 | Bourns SDR1005-R68ML, 0,68 µH | ENP-00140 | Handlötpads; kein 3D-Modell |
| R1 | 1 | 150 Ω, 0,1 %, ≤25 ppm/K, >0,125 W | ENP-00032 | THT 0207, Raster 10,16 mm |
| R2 | 1 | 4,7 kΩ | ENP-00005 | 1206 |
| R3 | 1 | 1 MΩ, 1 % | ENP-00071 | 1206 |
| R4 | 1 | 71,5 kΩ, 1 % | ENP-00072 | 1206 |
| R5 | 1 | 100 kΩ, 1 % oder besser | ENP-00016 | 1206; Enable-Pull-down |
| R6 | 1 | 220 kΩ, 1 % | ENP-00073 | 1206; Entladung |
| U1 | 1 | 24LC32A-I/SN | ENP-00102 | SOIC-8, Unterseite |
| U2 | 1 | ADS1115IDGS | ENP-00027 | TSSOP/VSSOP-10, 0,5 mm |
| U3 | 1 | LT8330S6 | ENP-00075 | TSOT-23-6 |
| J1, J2 | 2 | Buswahl 1×3, zugeschnitten | ENP-00143 | 2,54 mm |
| J6 | 1 | Adresswahl 2×4, zugeschnitten | ENP-00144 | 2,54 mm |
| J1, J2, J6 | 3 | Jumperkappe | ENP-00101 | Genau eine Kappe je Busheader und eine auf J6 |
| J3 | 1 | Modulstecker 2×7 | ENP-00059 | THT, Bottom-Mount |
| J4 | 1 | JST-PH 2-polig | ENP-00012 | Sondenanschluss |
| J5 | 0/1 | Messheader 1×4 | Optional | Darf DNP bleiben |
| PCB | 1 | AnalogHydroPressure 0.6 | ENP-00142 | 38 × 64 mm |

Artikelstamm: PCB **ENP-00142**, bestücktes Modul **ENK-00029**, Bausatz mit losen Teilen **ENK-00042**. Die Artikelzuordnungen sind kein Nachweis aktueller Lagerbestände. Die Bauteilreferenzen unterscheiden sich erheblich von Rev. 0.5. U1 = EEPROM, U2 = ADC, U3 = Boost; Modulstecker = J3.

Bereitlegen: Feinlötkolben, Vergrößerung, Multimeter, Oszilloskop mit kurzer Masseleitung, strombegrenzte 5-V-/3,3-V-Versorgung, I²C-Master, 4–20-mA-Testquelle und mindestens 1-W-Lastwiderstand mit 1,2 kΩ.

## 2. Bestückungsübersicht

### Vorderseite: Bestückungsplan

![analog-0.6: senkrechter Bestückungsplan Vorderseite](../../assets/board-views/analog-0.6/assembly-front.png){ .assembly-plan }

[Plan als PNG](../../assets/board-views/analog-0.6/assembly-front.png){ .md-button }

### Rückseite: Bestückungsplan

![analog-0.6: senkrechter Bestückungsplan Rückseite](../../assets/board-views/analog-0.6/assembly-back.png){ .assembly-plan }

[Plan als PNG](../../assets/board-views/analog-0.6/assembly-back.png){ .md-button }

Senkrechtes KiCad-Rendering der Leiterplatte ohne Bauteilmodelle. Kupfer, Lötstoppmaske und Bestückungsdruck entsprechen der PCB-Quelle. Rückseitenpläne werden von B.Cu aus betrachtet.


Die Bestückungspläne zeigen die Leiterplatte senkrecht zur jeweiligen Seite. Bestückungsdruck und Referenzen folgen der PCB-Quelle; eine Rückseitenansicht ist keine Kontaktansicht eines Kabelsteckers.

L1 hat kein hinterlegtes 3D-Modell und ist trotzdem zu bestücken. Nicht mit einer 68-µH-Spule verwechseln. U1, C1 und J3 liegen auf der Unterseite. H1/H2 haben 2,7-mm-Bohrungen; isolierende Befestigung mit passenden Abständen verwenden.

## 3. Löt-Reihenfolge

1. R2-R6 und C2-C7 bestücken; C7 muss für 50 V geeignet sein.
2. D1/D2, U2/U3 ausrichten und löten. U2-Pins einzeln unter Vergrößerung prüfen.
3. U1 und C1 auf der Unterseite bestücken; EEPROM-Pin 1 prüfen.
4. L1 plan verlöten und R1 ohne mechanische Spannung im 10,16-mm-Raster einsetzen.
5. J3 von unten einsetzen und mit Gegenbuchse rechtwinklig halten.
6. J1/J2, J6 und J4 auf der Oberseite bestücken; J5 nur bei Bedarf.
7. Reinigen, Brücken ausschließen und Kappen ausschließlich spannungsfrei setzen.

### D2 eindeutig zuordnen und ausrichten

**ENP-00106** ist die interne Artikelnummer; **B260S1F-7** die Hersteller-Bestellnummer. **SOD-123F** bezeichnet die Gehäuseform, nicht einen anderen Diodentyp. Die Bestückungsvorgabe ist eine Schottky-Diode von Diodes Incorporated mit 60 V Sperrspannung und 2 A Nennstrom. Auf dem kleinen Gehäuse steht als Typcode **B26**, ergänzt um einen Datumscode.

Der Polaritätsstreifen kennzeichnet die **Kathode K**. Sie gehört auf **D2 Pad 1 / +24V / C7.1**. Die andere Seite, **Anode A / Pad 2**, gehört an den **SW-Knoten von U3 und L1**. Verbindlich sind Padnummer und Netz, nicht die Leserichtung des Aufdrucks. Im KiCad-Schaltplan steht weiterhin der generische Symbolwert `D_Schottky`; die konkrete Bestückung wird durch diese Stückliste festgelegt.

[Herstellerdatenblatt B260S1F](https://www.diodes.com/datasheet/download/B260S1F.pdf): Gehäuse, Kennzeichnung und Polarität auf Seite 1, Abmessungen auf Seite 4.

## 4. Anschlüsse und Konfiguration

### Buswahl

| Bus | J1 / SDA | J2 / SCL |
| --- | --- | --- |
| I2C0 | 1–2 | 1–2 |
| I2C1 | 2–3 | 2–3 |

Mittelpin J1.2 führt zu U2.9, J2.2 zu U2.10. Beide Kappen immer gemeinsam auf denselben Bus setzen. U1 bleibt unabhängig davon fest auf I2C0.

### ADS1115-Adresse

| Adresse | Genau ein Pinpaar auf J6 brücken |
| --- | --- |
| 0x48 | 1–2, ADDR an GND |
| 0x49 | 3–4, ADDR an +3V3_SYS |
| 0x4A | 5–6, ADDR an SDA |
| 0x4B | 7–8, ADDR an SCL |

J6 niemals mit mehreren Kappen bestücken. In der Oberseitenansicht mit Platinentitel oben liegen die Adresspaare von links nach rechts als 0x4B, 0x4A, 0x49, 0x48. Verbindlich sind die Pinnummern.

### Modulstecker und Sonde

| Anschluss | Funktion |
| --- | --- |
| J3.1 / .2 / .4 | GND / +3V3_SYS / +5V |
| J3.3 | EEPROM_A0, slotabhängig |
| J3.5 / .6 | I2C0 SDA / SCL; EEPROM fest, ADC wählbar |
| J3.7 / .8 | I2C1 SDA / SCL für den ADC |
| J3.10 | AUX_GPIO2 → U3.4, Boost-Enable |
| J4.1 / .2 | +24V / LOOP_RETURN zur Zweileitersonde |
| J5.1 / .2 / .3 / .4 | GND / +24V / LOOP_RETURN / AIN0 |

J3.9 sowie SPI sind ohne Messfunktion. U1 hat A1 HIGH, A2 LOW, A0 an J3.3: Identifikation bei 0x52 in Slot A oder 0x53 in Slot B. AUX_GPIO2 ist am Mini A GPIO13, am Mini B GPIO14 und am Weather-Slot GPIO13. Die ADC-Adresse ist von der EEPROM-Adresse unabhängig.

!!! warning "Enable ist keine Lasttrennung"
    LOW an AUX_GPIO2 stoppt den Boost; über L1 und D2 bleibt ein passiver Pfad von 5 V zum Ausgang. C7 kann Restspannung halten. Vor Arbeiten alle Quellen trennen und Ausgang messen. Nie 24 V an AIN0 oder Mainboard-Signalpins anlegen.

## 5. Prüfung ohne Versorgung

- ☐ Keine niederohmigen Kurzschlüsse zwischen +5V, +3V3_SYS, +24V und GND; Kondensatorladeeffekte berücksichtigen.
- ☐ R1 = 150 Ω; D1/D2 und alle ICs korrekt orientiert.
- ☐ J1/J2 gleiche Buswahl; auf J6 genau eine Kappe.
- ☐ J4.1 an C7.1/+24V, J4.2 an R1.1/LOOP_RETURN; R1.2 an GND.
- ☐ U1.8/U2.8 an +3V3_SYS; U1.4/U2.3 an GND.
- ☐ U1.5/.6 an I2C0; J3.10 an U3.4 und R5.1.
- ☐ Keine Brücken an U2; J3 sitzt korrekt auf der Unterseite.

## 6. Erstinbetriebnahme

### Digitale Seite und ADC ohne Sonde

1. Ohne Sonde und stromlos verdrahten; R5 als Enable-Pulldown bestücken. Jumper passend setzen. Versorgung und Kurzschlussfreiheit prüfen.
2. Geeignetes Mainboard mit 3,3 V und 5 V verwenden. EEPROM-Erreichbarkeit und einen gültigen Moduldeskriptor getrennt prüfen.
3. Mit dem Teststand aus `feature/analog-hydro-pressure` unter Hardware/Provisioning das lokale Profil **EnvNode AnalogHydroPressure 0.6** und den richtigen Slot auswählen, aktuellen Inhalt lesen und das Schreiben ausdrücklich bestätigen. Das Mainboard-EEPROM nicht überschreiben.
4. Einen Sensor-Slot **ADS1115 AIN0** anlegen; Bus und Adresse gemäß Jumperstellung wählen, zunächst 1000 ms Intervall. Speichern und Sensoränderungen anwenden. Der aktuelle Prüfaufbau verwendet Slot A, EEPROM 0x52 und ADS1115 auf **I2C1 / 0x49**.
5. Ohne Sonde ist eine gültige Spannung nahe 0 V plausibel. Unter Messwerten erscheint die Eingangsspannung; Druck und Wasserstand werden noch nicht berechnet.
6. Für Rohwerte Netzwerkprotokollierung und erweiterte Diagnose des Sensor-Slots aktivieren. Das Ereignis `ads1115_sample` enthält `bus` (0 = I2C0, 1 = I2C1), `address` dezimal (73 = 0x49), vorzeichenbehafteten `raw`, Registerwert `config`, bei Erfolg `voltage_v` und `fault`.

Der Treiber misst AIN0 gegen GND mit PGA ±4,096 V, 128 SPS, Einzelmessung und deaktiviertem Komparator. 1 Code entspricht **125 µV**. Bei abgeschlossener Messung ist `config = 50051 = 0xC383` normal. Gemessen wurden **raw = 3, entsprechend 0,375 mV, fault = none**. Kleine negative Codes nahe Null werden nicht abgeschnitten. Der PGA-Bereich erlaubt keine Eingangsspannung oberhalb der ADC-Versorgung.

`Ungültig / eingeschränkt` ist keine erwartete Folge einer noch fehlenden Boost-Bestückung. Bei `write_failed` zuerst tatsächlichen Bus und Adresse prüfen: Im ersten Versuch stand der Sensor auf I2C0, die Jumper auf I2C1. Nach Korrektur und Anwenden der Sensoränderungen waren die Messungen gültig. Ein `raw = 0` zusammen mit einem Fehler ist kein gemessener Nullwert.

### Boost zunächst AUS prüfen

Sonde und Zusatzlast abgesteckt lassen. Multimeter auf Gleichspannung, Bezug an **J5.1 (GND)**. J5.2 führt den Versorgungsausgang, J5.3 LOOP_RETURN und J5.4 AIN0. Im deaktivierten Zustand wurden **ungefähr 5 V an J5.2** und nahe 0 V an J5.3/J5.4 bestätigt.

Der Pfad **+5V → L1 → D2 → Ausgang** bleibt auch bei Enable LOW leitfähig. C7 lädt sich deshalb ungefähr auf die Eingangsspannung abzüglich der lastabhängigen Diodenspannung. Der Netzname +24V bedeutet nicht, dass dort bei ausgeschaltetem Boost 24 V anliegen müssten. Enable ist keine galvanische Lasttrennung.

### Manueller Boost-Test ohne Last

1. Multimeter fest zwischen J5.1 und J5.2 anschließen; Messbereich für mehr als 24 V wählen. Sonde und Last bleiben abgesteckt.
2. **Diagnose → AnalogHydroPressure Boost-Test** öffnen (`/diagnostics/boost`). Für den erkannten Slot **30 Sekunden einschalten** wählen. Eine erneute Provisionierung ist dafür nicht nötig.
3. Erwartet sind etwa 24 V. Im Leerlauf wurden am Multimeter **23,9 V** bestätigt. Bei auffälliger Spannung, Stromaufnahme oder Erwärmung sofort ausschalten und Versorgung trennen.
4. **Sofort ausschalten** bzw. den Zeitablauf prüfen. Bestätigt ist ein Rückgang Richtung 5 V nach etwa **1–2 Sekunden**. C7/R6 und der passive Eingangspfad bestimmen den Verlauf.

Der Testzustand wird nicht gespeichert. Nach Neustart bleibt der Boost aus. EIN ist an eine passende Rev.-0.6-Modulinstanz gebunden; wiederholtes EIN verlängert einen laufenden Test nicht. Reprovisioning beendet den Test. Die Abschaltung erfolgt in der Anwendung und zusätzlich über einen unabhängigen ESP32-Timer. Die Webanzeige ist eine Momentaufnahme; Neuladen aktualisiert sie. R5 sichert Enable während Reset und vor der Modulidentifikation.

### Definierter Lasttest - nächster offener Schritt

Stromlos eine **1,2-kΩ-Last mit mindestens 1 W Nennleistung** zwischen J5.2 und J5.1 anschließen. Das entspricht bei 24 V ungefähr **20 mA und 0,48 W**. Erst danach den 30-Sekunden-Test starten. Ausgangsspannung, Einbruch, Ripple sowie Temperatur von U3/L1/D2 prüfen. Der Lastwiderstand darf warm werden. Dieser Test belastet die Versorgung direkt gegen GND; er prüft noch nicht den Shunt-/ADC-Messpfad.

Mehrere Widerstände können eine geeignete Last bilden, etwa 2 × 2,4 kΩ / 0,5 W parallel oder 2 × 600 Ω / 0,5 W in Reihe. Jeder Widerstand setzt dabei ungefähr 0,24 W um. Tatsächliche Werte und Nennleistungen prüfen. **Der Lasttest wurde noch nicht durchgeführt.**

### Messpfad und Sonde zuletzt

Nach bestandenem Versorgungstest mit einer geeigneten 4–20-mA-Testquelle den Messpfad bei 4, 12 und 20 mA gegen das Multimeter prüfen. Keine beliebige Spannung an J4 einspeisen und keine 24 V an AIN0 legen.

Die Sonde wird **als letzter Schritt** angeschlossen und mit der bisherigen Messung verglichen. Für die Kalibrierung mehrere bekannte senkrechte Eintauchtiefen des Sonden-Messpunkts unter der Wasseroberfläche verwenden. Referenzwerte und Flüssigkeit dokumentieren; Nullpunkt, Steigung und Wiederholbarkeit prüfen. Dieser Vergleich und die Sondenkalibrierung stehen noch aus.

## 7. Messprotokoll

Die folgenden Ist-Werte wurden vom Nutzer am realen Aufbau am **5. November 2026** gemeldet. Nicht dokumentierte Messungen bleiben ausdrücklich offen.

| Prüfung | Erwartung | Ist / Status |
| --- | --- | --- |
| +3V3_SYS / +5V direkt | Nominal 3,3 / 5 V | Keine separaten Ist-Werte protokolliert |
| Modul-EEPROM | Slot A 0x52 | Erreichbar; Rev.-0.6-Provisioning erfolgreich |
| ADC-Bus-/Adresswahl | 2 Busse × 4 Adressen | Alle 8 Kombinationen per Jumper erreichbar |
| Aktuelle ADC-Konfiguration | I2C1 / 0x49 / AIN0 | Bestätigt; Sensor-Slot 7 |
| ADC ohne Sonde | Nahe 0 V, gültig | raw 3; 0,375 mV; config 0xC383; fault none |
| Boost AUS, J5.2 gegen .1 | Nahe Eingangsspannung | Etwa 5 V bestätigt |
| J5.3 / J5.4 ohne Sonde | Nahe 0 V | Prüfung vom Nutzer als passend bestätigt |
| Boost EIN, ohne Last | Etwa 24 V | **23,9 V am Multimeter** |
| AUS / Zeitablauf | Rückgang Richtung 5 V | **Etwa 1–2 Sekunden** bestätigt |
| Boost mit 1,2 kΩ | Etwa 24 V bei ca. 20 mA | **Offen** |
| 4 / 12 / 20 mA am Shunt | 0,600 V / 1,800 V / 3,000 V | **Offen** |
| Ripple / Eingangsstrom / Temperatur | Unter definierter Last erfassen | **Offen** |
| Sonde / Referenzvergleich / Kalibrierung | Mehrere bekannte Eintauchtiefen | **Offen; Sonde zuletzt** |

Die Shuntwerte folgen U = I × 150 Ω. Leerlaufspannung und erfolgreiche Kommunikation sind keine Bestätigung der Lastfestigkeit oder Messgenauigkeit.

## 8. Fehlerbilder und Firmware

| Befund | Prüfen |
| --- | --- |
| ADC fehlt | Buskappen J1/J2, eine Adresskappe, Versorgung, U2-Lötstellen |
| Ungültig / write_failed | Laufenden Sensor-Bus und Adresse gegen Jumper prüfen; Änderungen speichern und anwenden |
| Andere ADC-Fehler | fault/config/raw aus ads1115_sample prüfen; Registerabweichung, Timeout oder Sättigung unterscheiden |
| Keine Boostfunktion | +5V, AUX_GPIO2, U3/L1/D2 und Rückkopplung R3/R4 |
| Restspannung trotz LOW | Passiver L1/D2-Pfad; kein Beweis für defekten Enable |
| Messfehler | R1, Teststrom, ADC-PGA, Filter und Bezugspotential |
| EEPROM antwortet, Modul bleibt unbekannt | Passender Descriptor und Firmwareprofil |

Der Teststand liegt im Branch `feature/analog-hydro-pressure`: ADC und Modulprofil ab Commit `ec7276b`, neutrale Provisioning-Bestätigung ab `1260631`, manueller Boost-Schalter ab `a0bf0ab`. Die Firmware trägt weiterhin die Versionsnummer 0.8.7; diese Funktionen sind damit nicht pauschal für jeden 0.8.7-Build zugesagt. Build und Flash führt der Nutzer aus.

Das Modulprofil reserviert AUX_GPIO2 und hält den Boost nach gültiger Identifikation zunächst LOW. Der ADS1115 wird separat im Sensor-Slot konfiguriert; Bus-/Adressänderungen erfordern keinen neuen Moduldeskriptor. Im Modulinventar bezeichnet `SensorConfigurationRequired` diesen manuellen Konfigurationspfad. Erst der manuelle Testschalter gibt den Boost vorübergehend frei. Eine Druck-/Wasserstandsberechnung oder automatische Sondenspeisung ist in dieser ersten Teststufe nicht freigegeben.

## 9. Abschluss und Prüfstand

Rev. 0.6 ist vom Nutzer fertig bestückt. ADC-Rohmessung, acht Bus-/Adresskombinationen, Modul-Provisioning, Boost-Leerlauf mit 23,9 V sowie Ausschalten/Zeitablauf mit 1–2 Sekunden Abbau sind bestätigt. Last-, Ripple-, Temperatur-, Genauigkeits- und Sondentests sind offen. Die Hardware ist damit teilweise erprobt, nicht vollständig abgenommen.

Rev. 0.5 liegt unter „Alte Revisionen“. Der Designreview vom Oktober nennt DRC einschließlich Zonenfüllung/Parität ohne Befund sowie ERC ohne Fehler und mit zehn Warnungen. Diese CAD-Ergebnisse sind historisch; es wurde für dieses Dokumentationsupdate kein neuer CAD-Prüflauf ausgeführt.

### Vorschlag für die nächste Platinenrevision

Eine **per Jumper zuschaltbare Testlast/Testschleife** vormerken. Vor Umsetzung klären, ob sie nur den 24-V-Ausgang belastet oder als separate Testfunktion auch den Shunt-Messpfad einbezieht. Widerstandswert, Verlustleistung, Wärmeabstand und Kennzeichnung auslegen; die Last muss im Normalbetrieb getrennt sein. Dies ist ein Vorschlag, keine Änderung an der gefertigten Rev. 0.6.

### Quellenstand

Dokumentiert ist der gespeicherte KiCad-Stand aus `analog-hydro-pressure`, Projekt `AnalogHydroPressure`, Basiscommit `22a23bd7c2d1eeedc8284dd62a1c876d9f3fd786`. Die Prüfsummen bestimmen den tatsächlichen Arbeitsstand einschließlich lokaler Änderungen; der Commit allein beschreibt diese nicht.

| Quelle | SHA-256 |
| --- | --- |
| 24VBoost.kicad_sch | `cd0a84deb00eb290ab596b9604f476b06d50300694f4aedb86c46addc5f0420d` |
| Analog.kicad_sch | `447e8534e54cfb9ef02fb16d72f3351dadf1a94b8d307a0a62f713d6e4933ac3` |
| AnalogHydroPressure.kicad_pcb | `922c80698c3d7b888f5c7f905ecb3e3dfc0098ac6227a8902e95c6f52a30463a` |
| AnalogHydroPressure.kicad_pro | `30fa158903dace3d5a136cffc23a9f3cca427e2d56e63312cce7ec86b020b512` |
| AnalogHydroPressure.kicad_sch | `abdc9c851af5464fd9510fa227b51d634a789c2d216f9b1fe4f82aaa6f35f55a` |

[Rendernachweis](../../assets/images/analog-0.6/provenance.json). Dokumentation: LicenseRef-EnvNode-Use-and-Redistribution-1.0, siehe [Lizenz](../../license.md). Drittanbieterrechte an KiCad-Modellen und Bibliotheken bleiben bestehen.
