---
title: Flex Duo 0.11.0 – Aufbau und elektrische Prüfung
pdf:
  id: flex-duo-0.11
  title: EnvNode Flex Duo
  subtitle: Aufbau und elektrische Prüfung
  hardware_revision: '0.11.0'
  document_version: '1.3'
  document_date: '2026-12-13'
  source_document_date: '2026-12-13'
  status: CAD-Stand dokumentiert, physische Abnahme offen
---

# Flex Duo 0.11.0 – Aufbau und elektrische Prüfung

Diese Anleitung gilt für **Flex Duo 0.11** mit dem Aufdruck **Rev. 0.11.0**
(Bausatz **ENK-00060**, Leerplatine **ENP-00205**). Für die Vorgängerplatine mit offener Stiftleiste
an TP1 gilt die [Anleitung für Mini 0.10.0](../mini/assembly.md).

!!! warning "Reset und Testreferenzen getrennt anschließen"
    RST1 und TP1 verwenden mechanisch gleiche Stecker. Bei lesbarem
    Revisionsaufdruck sitzt RST1 links oben und TP1 rechts oben. Prüfe
    beide Kabel vor dem Anschließen und beschrifte sie eindeutig.

[Anleitung als PDF](../../assets/downloads/EnvNode_Flex_Duo_Rev0.11.0_Anleitung.pdf){ .md-button }
[Revisionsstand](revisions/0.11.0.md){ .md-button }
[Produktübersicht](index.md){ .md-button }

## Platine erkennen

![Flex Duo mit Slot B links und Slot A rechts](../../assets/product-boards/flex-duo-0.11/3d-assembled-front.png){ .hero-board-view }

Die Revision steht unten links. Die 3D-Ansicht zeigt für U2 und die Sockelleisten
von U3 nur die Lötflächen. Bestücke und prüfe **ORing Power Classic 0.2 (ENK-00058)**
vor dem Einlöten auf U2. Lass den U3-Sockel für die ersten Messungen leer.
Für die aktive Prüfung benötigst du ein 38-poliges ESP32-DevKitC.

[Frontansicht](../../assets/product-boards/flex-duo-0.11/2d-assembled-front.png) ·
[Rückansicht](../../assets/product-boards/flex-duo-0.11/2d-assembled-back.png)

### Lage der Baugruppen

| Bereich | Bauteile | Prüfschwerpunkt |
| --- | --- | --- |
| Mitte | U3-Sockel, U1, C1 | Sockelausrichtung, EEPROM Pin 1, Antennenfreiraum |
| Slot A rechts | J1, R1/R2, J3/J4, NT1 | Slot-Adresse, Steckerorientierung |
| Slot B links | J2, R3/R4, J5/J6, NT2 | Slot-Adresse, Steckerorientierung |
| Außenkanten | J7-J10 | JST-SH MP-Laschen und 1-mm-Pins |
| Unterkante außen | ADC1, ADC2 | JST-PH, Pin 1 und Kabelbelegung |
| Unterkante Mitte | U2 | Castellations, Fluchtung und Lötbrücken |

## 1. Baugruppen und Teile

### 1.1 Elektronische Bestückung

| Ref. | Anz. | Wert / Funktion | EnvNode-Part | Footprint / Hinweis |
| --- | --- | --- | --- | --- |
| C1, C2 | 2 | 100 nF, X7R | ENP-00006 | 1206; C1: +5V, C2: +3V3_SYS |
| R1-R4 | 4 | 4,7 kOhm, 1 % | ENP-00005 | 1206, I2C-Pull-ups |
| J3-J6 | 4 | Stiftleisten 1×2 aus acht Kontaktpositionen | ENP-00145 | 2,54 mm |
| J3-J6 | 4 | Abnehmbare Jumperkappen | ENP-00101 | Für die Pull-up-Leisten |
| D1, D2 | 2 | 1N4148W, Testreferenz | ENP-00033 | SOD-123 auf D_1206-Pads; Passform siehe TP1 |
| RST1 | 1 | Resetanschluss, JST-PH 1×2 | ENP-00132 | JST-PH-kompatibel, 2,00 mm; Pin 1 GND, Pin 2 EN |
| TP1 | 1 | Testreferenzen, JST-PH 1×2 | ENP-00012 | B2B-PH-K-S, 2,00 mm, vertikal |
| U1 | 1 | 24LC32, Board Identity | ENP-00102 | SOIC-8, I2C0-Adresse 0x50 |
| U2 | 1 | ORing Power Classic 0.2 | ENK-00058 | Bausatz vorab bestücken und prüfen |
| J1, J2 | 2 | Modulsockel 2 x 7 | ENP-00109 | 2,54 mm, vertikale Buchsenleiste |
| J7-J10 | 4 | JST-SH, 4-polig, top-entry | ENP-00122 | BM04B-SRSS-TB, 1,00 mm |
| ADC1, ADC2 | 2 | JST-PH, 4-polig, vertikal | ENP-00025 | B4B-PH-K, 2,00 mm |
| NT1, NT2 | 2 | Net-Tie | - | PCB-Struktur; kein Kaufteil |
| PCB | 1 | EnvNode Flex Duo 0.11.0 | ENP-00205 | Revisionsgebundene Platine |
| U3-Sockel | 2 | DevKit-Sockel 1×19 | ENP-00004 | Aus 1×20 auf 19 kürzen |

[ORing Power Classic 0.2](../oring-power/bringup-0.2.md) wird über J1 versorgt.
Für die passive Anschlussprüfung vor der Montage den Ausgangszustand dokumentieren.
Bei montiertem Modul beide Brücken für die passive Prüfung entfernen.
Vor dem Versorgungstest Tester und Referenzkabel abziehen und J2 und J3
spannungsfrei stecken.

### 1.2 Mechanik

| Teil | Anz. | Hinweis |
| --- | --- | --- |
| EnvNode Flex Duo PCB Rev. 0.11.0 | 1 | Titelblock und Silkscreen müssen Rev. 0.11.0 zeigen |
| H1-H4 | 4 | M2,5-Stützpunkte für Tochterplatinen |
| H5-H8 | 4 | 4,5-mm-NPTH für BOX4U-Gehäuse |

Den tatsächlich bestückten ORing-Modulstand im Protokoll erfassen. Jumperleisten und Kappen sind Kaufteile; Net-Ties sind PCB-Strukturen. ESP32-Variante elektrisch und mechanisch prüfen. EnvNode-eigene Inhalte: siehe LICENSE (LicenseRef-EnvNode-Use-and-Redistribution-1.0).

## 2. Bestückungsplan

![Flex Duo 0.11.0, Bestückungsdruck der Vorderseite](../../assets/board-views/flex-duo-0.11/assembly-front.png){ .assembly-plan }

[Bestückungsplan als PNG](../../assets/board-views/flex-duo-0.11/assembly-front.png){ .md-button }
[Rückseite ohne Bauteile](../../assets/product-boards/flex-duo-0.11/2d-bare-back.png){ .md-button }

| Linke Kante von oben nach unten | Rechte Kante von oben nach unten |
| --- | --- |
| RST1 für den Reset | TP1 für den Testadapter |
| J9 und J10 an I2C1 | J8 und J7 an I2C0 |
| ADC2 an GPIO35 | ADC1 an GPIO34 |

Die ADC-Stecker sind gegeneinander gedreht. Richte dich nach den aufgedruckten
Signalen neben dem jeweiligen Anschluss.

Die Referenzen ADC1 und ADC2 bezeichnen die beiden Steckverbinder. Beide Signale gehören intern zum ADC1-Peripherieblock des ESP32: GPIO34 = ADC1_CH6 und GPIO35 = ADC1_CH7.

## 3. Orientierung und Lötreihenfolge

### 3.1 Kritische Orientierung

- ☐ U1: Pin 1 anhand Punkt/Kerbe und PCB-Markierung ausrichten.

- ☐ U3-Sockel: Beide Sockelleisten gerade, parallel und mit der vorgesehenen Reihenweite ausrichten.

- ☐ J7-J10: Stecköffnung nach oben; mechanische Pads plan auflegen und vollständig benetzen.

- ☐ ADC1/ADC2: Pin 1 ist GND. Stecköffnung und Kabelbelegung vor dem Verlöten prüfen.

- ☐ U2: Pinfolge und Außenkontur des ORing-Power-Moduls mit dem Carrier-Aufdruck abgleichen.

- ☐ J1/J2: Pin 1, Bestückungsseite und rechtwinklige Ausrichtung kontrollieren.

### 3.2 Empfohlene Reihenfolge

| Schritt | Gruppe | Vorgehen |
| --- | --- | --- |
| 1 | R1-R4, NT1/NT2, C1/C2, D1/D2 | Kleine SMD-Teile zuerst; Net-Ties unter Vergrößerung prüfen. |
| 2 | U1 | SOIC-8 ausrichten, einen Pin fixieren, Lage prüfen, fertig löten. |
| 3 | J7-J10 | MP-Pads zuerst fixieren; danach vier Signalpins löten. |
| 4 | ADC1/ADC2, RST1, TP1, J3-J6 | Plan und rechtwinklig ausrichten; THT-Pins löten. |
| 5 | J1/J2 | Buchsenleisten gerade ausrichten und THT-Pins löten. |
| 6 | U2 | Geprüftes ORing-Power-Modul ausrichten und Castellations verlöten. |
| 7 | U3-Sockel | Zwei auf 19 Kontakte gekürzte Sockelleisten ausrichten und einlöten. |

## 4. Anschluss- und Adressbelegung

### 4.1 I2C / Qwiic

| Stecker | Bus | Pin 1 | Pin 2 | Pin 3 | Pin 4 |
| --- | --- | --- | --- | --- | --- |
| J7, J8 | I2C0 | GND | +3V3_SYS | SDA | SCL |
| J9, J10 | I2C1 | GND | +3V3_SYS | SDA | SCL |

J3-J6 bleiben für die Erstprüfung ohne Kappen. Für einen Bus beide zugehörigen Jumperkappen nur aufsetzen, wenn das Mainboard die Pull-up-Verantwortung übernehmen soll.

### 4.2 ADC/GPIO-Anschlüsse

| Stecker | Pin 1 | Pin 2 | Pin 3 | Pin 4 | ESP32-Signal |
| --- | --- | --- | --- | --- | --- |
| ADC1 | GND | +5V | ADC1 | +3V3_SYS | GPIO34 / ADC1_CH6 |
| ADC2 | GND | +5V | ADC2 | +3V3_SYS | GPIO35 / ADC1_CH7 |

GPIO34 und GPIO35 sind reine Eingänge. Sie können nicht als Digitalausgänge oder PWM-Ausgänge verwendet werden und besitzen keine internen Pull-up-/Pull-down-Widerstände.

Der Signaleingang ist nicht 5-V-tolerant. Pin 2 liefert +5 V ausschließlich zur Sensorversorgung; der Sensor-Ausgang an Pin 3 muss im zulässigen 3,3-V-Eingangsbereich bleiben. Pin 4 stellt alternativ +3V3_SYS bereit. +5 V und +3V3_SYS dürfen nicht miteinander verbunden werden.

### 4.3 Identität und Modulslots

| Funktion | Bus / Adresse | Festlegung |
| --- | --- | --- |
| Mainboard U1 | I2C0 / 0x50 | A0=A1=A2=0, WP=GND |
| Slot A Modul-EEPROM | I2C0 / 0x52 | Pin 3 über NT1 an GND |
| Slot B Modul-EEPROM | I2C0 / 0x53 | Pin 3 über NT2 an +3V3_SYS |

### Steckbare I²C-Pull-ups

| Kappe | Widerstand | Leitung |
| --- | --- | --- |
| J3 | R1, 4,7 kΩ | I2C0_SCL |
| J4 | R2, 4,7 kΩ | I2C0_SDA |
| J5 | R3, 4,7 kΩ | I2C1_SCL |
| J6 | R4, 4,7 kΩ | I2C1_SDA |

Ohne Kappe ist der jeweilige Pull-up getrennt. Die beiden Kappen eines Busses gemeinsam setzen, wenn dort keine ausreichenden externen Pull-ups vorhanden sind. Nur spannungsfrei umstecken.

## Reset und Testadapter

### RST1: externer Reset

| Pin | Signal | Prüfung ohne Versorgung |
| --- | --- | --- |
| 1 | GND | Direkter Durchgang zur Mainboardmasse |
| 2 | EN / CHIP_PU | Durchgang zu U3 Sockelpin 2 |

Ein potentialfreier Schließertaster zwischen beiden Pins setzt das DevKit zurück.
Ein dauerhafter Schluss hält den ESP32 deaktiviert. Vor dem Verdrahten ausschalten;
keine externe Spannung einspeisen. RST1.1 ist echte DUT-Masse, während TP1.1 ein
diodengetrennter Prüfkontakt ist. Beide Anschlüsse dürfen nicht vertauscht werden.

Mit entfernter Versorgung den offenen Taster und die Pinfolge prüfen. Danach
mit eingesetztem DevKit einschalten, kurz betätigen und erneuten Firmwarestart
kontrollieren. Für die passive Testerprüfung DevKit und alle DUT-Versorgungen
entfernen; das Reset-Prüfpigtail am Controller führt Messkontakte, keine permanente
Verbindung zur Tester-Masse.

### TP1: Referenzen für den Testadapter

Verwende einen zweipoligen JST-PH-Gegenstecker im Raster 2,00 mm.
Prüfe die Pinfolge am Platinenaufdruck und am abgezogenen Kabel.
Die beiden Messkontakte müssen getrennt bleiben.

| TP1-Pin | Verbindung am Mainboard | Erwartung im Diodentest |
| --- | --- | --- |
| 1 | D1-Kathode; D1-Anode an GND | Rot an GND, Schwarz an TP1.1: Durchlassrichtung |
| 2 | D2-Kathode; D2-Anode an +3V3_SYS | Rot an +3V3_SYS, Schwarz an TP1.2: Durchlassrichtung |

TP1 ist **kein Versorgungseingang** und kein direkter Masseanschluss. Nur mit ausgeschaltetem, vollständig abgetrenntem DUT und entferntem DUT-DevKit testen; das separate Provisioning-Kabel bleibt abgezogen. Messstromrichtung und Diodenabfall im Testprofil berücksichtigen. Pin 1 wird mit MB_GND, Pin 2 mit MB_3V3_SYS des Input-Adapters verbunden. Gegenrichtung und Fremdversorgung sind nicht durch eine reine Durchgangsprüfung qualifiziert.

C2 zwischen +3V3_SYS und GND sowie die Orientierung von D1/D2 vor Einschalten prüfen. Der zugeordnete Einkaufsartikel ENP-00033 hat SOD-123; die CAD-Pads heißen D_1206. Passform und Kathodenlage vor dem Löten am realen Bauteil bestätigen.

## 5. Prüfungen ohne Versorgung

- ☐ Alle SMD- und THT-Lötstellen unter Vergrößerung geprüft.

- ☐ Kein niederohmiger Kurzschluss zwischen +5V und GND.

- ☐ Kein niederohmiger Kurzschluss zwischen +3V3_SYS und GND.

- ☐ Kein Durchgang zwischen +5V und +3V3_SYS an ADC1/ADC2.

- ☐ ADC1/ADC2: Pin 1=GND, Pin 2=+5V, Pin 3=Signal, Pin 4=+3V3_SYS.

- ☐ GPIO34/35-Signalpfade haben Durchgang zwischen U3 und jeweiligem Pin 3.

- ☐ U1 Pin 1 korrekt; A0, A1, A2 und WP haben Durchgang zu GND.

- ☐ NT1 setzt Slot A auf GND; NT2 setzt Slot B auf +3V3_SYS.

- ☐ J7-J10: keine Brücken zwischen den 1-mm-Pads.

- ☐ J3-J6 sind ohne Kappen, sofern nicht anders dokumentiert.

- ☐ U2 sitzt plan; jede Castellation ist sichtbar benetzt.

- ☐ J1/J2 stehen gerade und sind frei von Lötbrücken.

Halbleiter, Kondensatoren und das Power-Modul können zeitabhängige oder richtungsabhängige Widerstandswerte verursachen. Auffällige Messungen mit Polaritätswechsel und Vergleichsmessung bewerten.

## 6. Elektrische Erstprüfung

Grundregel: Erste Inbetriebnahme ohne ESP32-DevKitC, Tochterplatinen und externe ADC-Sensoren. Nur eine 5-V-Quelle verwenden. Labornetzteil zunächst auf 5,0 V und etwa 100 mA begrenzen.

### 6.1 Versorgung ohne U3

| Schritt | Aktion / Erwartung |
| --- | --- |
| 1 | 5,0 V über den vorgesehenen Eingang des ORing-Power-Moduls einspeisen. |
| 2 | Bei Strombegrenzung, Erwärmung oder Geruch sofort ausschalten. |
| 3 | +5V am Carrier, an beiden Modulsockeln und ADC1/ADC2 Pin 2 kontrollieren. |
| 4 | +3V3_SYS an U1, J7-J10 Pin 2 und ADC1/ADC2 Pin 4 messen. |
| 5 | ADC1/ADC2 Pin 3 darf ohne Signalquelle keine Überspannung führen. |
| 6 | Ruhestrom dokumentieren und mit einer bekannten guten Baugruppe vergleichen. |

### 6.2 Funktionsprüfung mit separatem ESP32-DevKitC

- ☐ Versorgung ausschalten und das separate DevKitC ohne Reihenversatz in U3 einsetzen. USB-Ende und Antennenseite anhand der PCB-Markierung prüfen.

- ☐ Strombegrenzt einschalten; Firmware-Start und +3V3_SYS prüfen.

- ☐ GPIO34 und GPIO35 zunächst als hochohmige Eingänge konfigurieren.

- ☐ Bekannte Signalspannung über Strombegrenzung einspeisen: 0 V, ca. 1,0 V und max. 3,3 V.

- ☐ ADC-Rohwerte und skalierte Werte dokumentieren; keine Spannung über +3V3_SYS anlegen.

- ☐ Bei gestecktem J3 keine unabhängige USB-Versorgung am DevKit parallel zu J1 anschließen.
Nach erfolgreicher elektrischer Prüfung folgt die
[Geräte- und Netzwerkeinrichtung](../../firmware/configuration.md).
Board Identity und Modulzuordnung beschreibt zentral
[Hardware und Provisioning](../../firmware/provisioning.md).

## 7. Bus-, EEPROM-, Modul- und GPIO-Prüfung

- ☐ I2C0 und I2C1 ohne externe Geräte prüfen; SDA/SCL müssen mit wirksamen Pull-ups HIGH sein.

- ☐ I2C0-Scan: Mainboard-U1 muss auf 0x50 antworten.

- ☐ Board Identity auslesen. Für PCB 0.11.0 das [Profil](../../firmware/provisioning.md) `flex-duo-0.11-pcb0.11.0` prüfen (Familien-ID 2, Revision 0.11). Vorhandene gültige Daten erhalten. Nach dem Provisioning Identity und Portbelegung zurücklesen.

- ☐ Unbestückte Slots dürfen keine Antwort auf 0x52 oder 0x53 erzeugen.

- ☐ Slot-A-Modul einzeln prüfen: optionaler Modul-EEPROM auf 0x52.

- ☐ Slot-B-Modul einzeln prüfen: optionaler Modul-EEPROM auf 0x53.

- ☐ J7/J8 als I2C0 und J9/J10 als I2C1 mit einem bekannten Testgerät prüfen.

- ☐ ADC1/GPIO34 und ADC2/GPIO35 jeweils mit drei bekannten Spannungswerten prüfen.

- ☐ Offenen Eingang nicht als definierten LOW- oder HIGH-Pegel interpretieren; externe Beschaltung muss einen Pegel vorgeben.

- ☐ Nach jedem Modul Stromaufnahme, +5V und +3V3_SYS erneut kontrollieren.

Module und Kabel nur spannungsfrei einsetzen. Reihenversatz, gedrehte Stecker oder ein falsch belegtes ADC-Kabel können Versorgungsschienen und ESP32-Eingänge beschädigen.

## 8. Messprotokoll

| Prüfpunkt | Soll | Messwert / Bemerkung |
| --- | --- | --- |
| +5V am U2-Carrier | 4,75-5,25 V |  |
| +3V3_SYS ohne U3 | ca. 3,3 V |  |
| ADC1/ADC2 Pin 2 | ca. 5 V |  |
| ADC1/ADC2 Pin 4 | ca. 3,3 V |  |
| ADC1 GPIO34 | 0 / 1 / 3,3 V plausibel |  |
| ADC2 GPIO35 | 0 / 1 / 3,3 V plausibel |  |
| U1 I2C-Adresse | 0x50 |  |
| Slot A / Slot B | 0x52 / 0x53, falls bestückt |  |
| I2C0 / I2C1 | beide Busse funktionsfähig |  |
| Firmware-Start | fehlerfrei |  |

### Seriennummer / Board Identity

| Feld | Eintrag |
| --- | --- |
| BoardProfileId |  |
| Board-Identity-Revision | Gelesene Revision eintragen |
| Seriennummer |  |
| Provisioniert am / durch |  |
| CRC / Read-back geprüft |  |

## 9. Abschluss und Prüfstand

Die Profile für EnvNode 0.9.0 und Tester 0.18.0 sind noch nicht veröffentlicht. Firmware- und Testerversion im Protokoll festhalten.

Die physische Abnahme von PCB 0.11.0 steht aus. Dokumentiere alle Messungen
an der vorliegenden Platine und kennzeichne ausgelassene Prüfungen.

| Freigabeschritt | Eintrag |
| --- | --- |
| PCB-Revision / Seriennummer | |
| Versorgung ohne DevKit geprüft | |
| C1 und C2 / EEPROM 0x50 geprüft | |
| Pull-up-Kappenstellung beider Busse | |
| TP1-Diodenprüfung | |
| RST1 / Resetfunktion | |
| ADC-, I²C- und Modultest | |
| Aufbau geprüft am / durch | |

### Quellenstand

Der Vergleich mit Mini 0.10.0 ergab dieselbe Netzzuordnung für alle 139
Kombinationen aus Referenz und Padnummer. Das ersetzt weder ERC und DRC
noch den Test der gefertigten Platine.

| Quelle | SHA-256 |
| --- | --- |
| EnvNode Flex Duo.kicad_pcb | `93dc80b0db0728fe0db9309307081d596aa148d1b61e0cdfc79103eef13b5aa7` |
| EnvNode Flex Duo.kicad_sch | `64c06fcd43382aa6d117fa7e5581b3d9472a0a73c12dcab29414e1d4c8c7f1b9` |
