---
title: Sense Uno 0.5 – Aufbau und elektrische Prüfung
pdf:
  id: sense-uno-0.5
  title: EnvNode Sense Uno
  subtitle: Aufbau und elektrische Prüfung
  hardware_revision: '0.5'
  document_version: '1.3'
  document_date: '2026-12-13'
  source_document_date: '2026-12-13'
  status: CAD-Stand dokumentiert, physische Abnahme offen
---

# Sense Uno 0.5 – Aufbau und elektrische Prüfung

Diese Anleitung gilt für **EnvNode Sense Uno 0.5** (Bausatz **ENK-00059**, Leerplatine **ENP-00206**). Für eine Platine mit
offener Stiftleiste an TP1 verwende die [Anleitung für Weatherstation 0.4](../weatherstation/assembly.md).

!!! warning "TP1 und RST1 vor dem Anschließen prüfen"
    Beide Anschlüsse verwenden denselben zweipoligen JST-PH-Stecker.
    TP1 führt zu den Testdioden, RST1 zu Masse und Reset. Beschrifte beide Kabel
    und kontrolliere den Platinenaufdruck vor jedem Anschluss.

[Anleitung als PDF](../../assets/downloads/EnvNode_Sense_Uno_Rev0.5_Anleitung.pdf){ .md-button }
[Revisionsstand](revisions/0.5.md){ .md-button }
[Produktübersicht](index.md){ .md-button }

## Platine erkennen

![Sense Uno 0.5 von vorne mit JST-PH an TP1 und RST1](../../assets/product-boards/sense-uno-0.5/3d-assembled-front.png){ .hero-board-view }

Auf der Vorderseite steht die Revision unter dem DevKit-Platz. Die 3D-Ansicht
zeigt die Lötflächen für das ORing-Modul U1 und die Sockelleisten von U3
ohne Bauteilmodelle. Beide gehören zur Bestückung.

[Frontansicht](../../assets/product-boards/sense-uno-0.5/2d-assembled-front.png) ·
[Rückansicht](../../assets/product-boards/sense-uno-0.5/2d-assembled-back.png)

Bestücke und prüfe den Bausatz **ORing Power Classic 0.2 (ENK-00058)**
vor dem Einlöten des fertigen Moduls auf U1. Verwende dafür die Anleitung zur Revision 0.2. Für die ersten Messungen bleibt der U3-Sockel leer.
Für die aktive Prüfung wird ein kompatibles 38-poliges ESP32-DevKitC benötigt.

### Lage der Baugruppen

Die Angaben beziehen sich auf die Vorderseite mit den GPIO-Anschlüssen oben.

| Bereich | Bauteile | Prüfschwerpunkt |
| --- | --- | --- |
| Links oben | RST1 neben U3 | Resetleitung an EN und GND |
| Links unten | TP1 unter D1/D2 | Getrennte Messleitungen, keine Jumperkappe |
| Mitte / links | U3-Sockel, U2, C1 | Sockelausrichtung, EEPROM Pin 1, Antennenfreiraum |
| Rechts | J5, H1/H2 | Modulsockel, Pin 1 und mechanischer Freiraum |
| Rechte Kante | I2C0_1-4, I2C1_1-4 | Top-entry, MP-Laschen und Buszuordnung |
| Obere / linke Kante | ADC1-4, GPIO-Stecker | Signalbeschriftung und einheitliche Pinfolge |
| Unterkante | U1 | Castellations, Fluchtung, Lotmenge und Brücken |

## 1. Baugruppen und Teile

### 1.1 Elektronische Bestückung

| Ref. | Anz. | Wert / Funktion | EnvNode-Part | Footprint / Hinweis |
| --- | --- | --- | --- | --- |
| C1, C2 | 2 | 100 nF, X7R | ENP-00006 | 1206; C1: +5V, C2: +3V3_SYS |
| R1-R4 | 4 | 4,7 kOhm, 1 % | ENP-00005 | 1206, I2C-Pull-ups |
| J1-J4 | 4 | Stiftleisten 1×2 aus insgesamt acht Kontaktpositionen | ENP-00145 | 2,54 mm |
| J1-J4 | 4 | Abnehmbare Jumperkappen | ENP-00101 | Für die Pull-up-Leisten |
| D1, D2 | 2 | 1N4148W, Testreferenz | ENP-00033 | SOD-123 auf D_1206-Pads; Passform siehe TP1 |
| RST1 | 1 | Resetanschluss, JST-PH 1×2 | ENP-00132 | JST-PH-kompatibel, 2,00 mm; Pin 1 GND, Pin 2 EN |
| TP1 | 1 | Testreferenzen, JST-PH 1×2 | ENP-00012 | B2B-PH-K-S, 2,00 mm, vertikal |
| U1 | 1 | ORing Power Classic 0.2 | ENK-00058 | Bausatz vorab bestücken und prüfen |
| U2 | 1 | 24LC32, Board Identity | ENP-00102 | SOIC-8, I2C0-Adresse 0x50 |
| J5 | 1 | Modulsockel 2 x 7 | ENP-00109 | 2,54 mm, vertikale Buchsenleiste |
| I2C0_1-I2C0_4 | 4 | JST-SH, 4-polig, top-entry | ENP-00122 | BM04B-SRSS-TB, 1,00 mm |
| I2C1_1-I2C1_4 | 4 | JST-SH, 4-polig, top-entry | ENP-00122 | BM04B-SRSS-TB, 1,00 mm |
| ADC1-ADC4 | 4 | JST-PH, 4-polig, top-entry | ENP-00025 | B4B-PH-K, 2,00 mm |
| GPIO1-GPIO6 | 6 | JST-PH, 4-polig, top-entry | ENP-00025 | B4B-PH-K, 2,00 mm |
| PCB | 1 | Sense Uno 0.5 | ENP-00206 | Revisionsaufdruck vor der Bestückung prüfen |
| U3-Sockel | 2 | DevKit-Sockel 1×19 | ENP-00004 | Aus 1×20 auf 19 kürzen |

[ORing Power Classic 0.2](../oring-power/bringup-0.2.md) wird über J1 versorgt.
Für die passive Anschlussprüfung vor der Montage den Ausgangszustand dokumentieren.
Bei montiertem Modul beide Brücken für die passive Prüfung entfernen.
Vor dem Versorgungstest Tester und Referenzkabel abziehen und J2 und J3
spannungsfrei stecken.

### 1.2 Mechanik

Die PCB-Geometrie ist für das BOX4U-Gehäuse 5U310700 vorgesehen.

| Teil | Anz. | Hinweis |
| --- | --- | --- |
| EnvNode Sense Uno PCB Rev. 0.5 | 1 | Titelblock und Silkscreen müssen Rev. 0.5 zeigen |
| H1-H2 | 2 | M2,5-Stützpunkte für Tochterplatinen |
| H3-H6 | 4 | 4,5-mm-NPTH für BOX4U-Gehäuse |

Den tatsächlich bestückten ORing-Modulstand im Protokoll erfassen. Jumperleisten und Kappen sind Kaufteile; Net-Ties sind PCB-Strukturen. ESP32-Variante elektrisch und mechanisch prüfen. EnvNode-eigene Inhalte: siehe LICENSE (LicenseRef-EnvNode-Use-and-Redistribution-1.0).

## 2. Bestückungsplan

![Senkrechte Ansicht der Vorderseite mit Bestückungsdruck](../../assets/board-views/sense-uno-0.5/assembly-front.png){ .assembly-plan }

[Bestückungsplan als PNG](../../assets/board-views/sense-uno-0.5/assembly-front.png){ .md-button }
[Rückseite ohne Bauteile](../../assets/product-boards/sense-uno-0.5/2d-bare-back.png){ .md-button }

Bei lesbarem Revisionsaufdruck liegen die GPIO-Anschlüsse oben und die
I²C-Anschlüsse rechts. **RST1** sitzt links oben neben U3, **TP1** links unten
unter den Dioden. Prüfe vor dem Löten die Ausrichtung beider JST-PH-Gehäuse
anhand der aufgedruckten Konturen.

## 3. Orientierung und Lötreihenfolge

### 3.1 Kritische Orientierung

- ☐ Zweipolige JST-PH gerade und bündig einsetzen. Bei lesbarem Revisionsaufdruck sitzt RST1 links oben und TP1 links unten.

- ☐ U2: Pin 1 anhand Punkt/Kerbe und PCB-Markierung ausrichten.

- ☐ U3-Sockel: Beide Sockelleisten gerade, parallel und mit der vorgesehenen Reihenweite ausrichten.

- ☐ I2C0_1-4 und I2C1_1-4: Stecköffnung zeigt nach oben; mechanische Pads plan auflegen und vollständig benetzen.

- ☐ ADC1-4 und GPIO-Stecker: Pin 1 und Außenbeschriftung kontrollieren; alle Buchsen rechtwinklig ausrichten.

- ☐ U1: Pinfolge und Außenkontur des ORing-Power-Moduls mit dem Carrier-Aufdruck abgleichen.

- ☐ J5: Pin 1, Bestückungsseite und rechtwinklige Ausrichtung kontrollieren.

### 3.2 Empfohlene Reihenfolge

| Schritt | Gruppe | Vorgehen |
| --- | --- | --- |
| 1 | R1-R4, J1-J4, C1/C2, D1/D2 | Kleine SMD-Teile zuerst; Jumperkappen zunächst abziehen. |
| 2 | U2 | SOIC-8 ausrichten, einen Pin fixieren, Lage prüfen, restliche Pins löten. |
| 3 | JST-SH | MP-Pads zuerst fixieren; danach vier Signalpins löten. |
| 4 | JST-PH und J5 | Buchsen gerade ausrichten und alle Pins löten. |
| 5 | U1 | Fertig geprüftes ORing-Power-Modul exakt ausrichten und Castellations verlöten. |
| 6 | U3-Sockel | Zwei auf 19 Kontakte gekürzte Sockelleisten ausrichten und einlöten. |

## 4. Anschluss- und Adressbelegung

### 4.1 I2C / Qwiic

| Stecker | Bus | Pin 1 | Pin 2 | Pin 3 | Pin 4 |
| --- | --- | --- | --- | --- | --- |
| I2C0_1-I2C0_4 | I2C0 | GND | +3V3_SYS | SDA | SCL |
| I2C1_1-I2C1_4 | I2C1 | GND | +3V3_SYS | SDA | SCL |

Pull-ups: J1/J2 schalten die SCL/SDA-Pull-ups für I2C0, J3/J4 entsprechend für I2C1. Beide Jumperkappen eines Busses nur aufsetzen, wenn das Mainboard die Pull-up-Verantwortung übernehmen soll. Keine einzelnen Leitungen eines Paares aktivieren und keine unnötigen parallelen Pull-ups erzeugen.

### 4.2 ADC- und GPIO-Anschlüsse

| Steckergruppe | Pin 1 | Pin 2 | Pin 3 | Pin 4 |
| --- | --- | --- | --- | --- |
| ADC1-ADC4 | GND | +5V | ADC1-ADC4 | +3V3_SYS |
| GPIO1-GPIO6 | GND | +5V | GPIO-Zuordnung siehe Tabelle unten | +3V3_SYS |

| Stecker | ESP32-GPIO |
| --- | --- |
| GPIO1 | GPIO14 |
| GPIO2 | GPIO16 |
| GPIO3 | GPIO17 |
| GPIO4 | GPIO27 |
| GPIO5 | GPIO32 |
| GPIO6 | GPIO4 |

Achtung: Pin 2 führt 5 V, Pin 4 führt 3,3 V. Sensoren und Pigtails vor dem Einstecken gegen diese Pinfolge prüfen. Die ADC-Leitungen sind direkte ESP32-ADC-Eingänge und besitzen auf dem Mainboard keine zusätzliche Überspannungs- oder Analogfilterstufe.

### 4.3 Identität und Modulslot

| Funktion | Bus / Adresse | Festlegung |
| --- | --- | --- |
| Mainboard U2 | I2C0 / 0x50 | A0=A1=A2=0, WP=GND |
| Slot A Modul-EEPROM | I2C0 / 0x52 | J5 Pin 3 liegt auf GND |

### Zuordnung der direkten ADC-Eingänge

ADC1 = GPIO34 / ADC1_CH6; ADC2 = GPIO35 / ADC1_CH7; ADC3 = GPIO36 / ADC1_CH0; ADC4 = GPIO39 / ADC1_CH3. Diese vier GPIOs sind Eingänge. GPIO33 / ADC1_CH5 liegt am Modulslot J5.9, nicht am separaten JST-PH-Anschluss.

## 5. Schnittstellen und Versorgung

### 5.1 EnvNode-Modulslot J5

| Pin | Signal | Pin | Signal |
| --- | --- | --- | --- |
| 1 | GND | 2 | +3V3_SYS |
| 3 | EEPROM_A0 = GND | 4 | +5V |
| 5 | I2C0_SDA | 6 | I2C0_SCL |
| 7 | I2C1_SDA | 8 | I2C1_SCL |
| 9 | GPIO33 / AUX_GPIO1 | 10 | GPIO13 / AUX_GPIO2 |
| 11 | SPI MOSI | 12 | SPI MISO |
| 13 | SPI SCK | 14 | SPI CS |

### 5.2 ORing-Power-Carrier U1

| U1 Pin | Signal | Mainboard-Nutzung |
| --- | --- | --- |
| 1 | GND | Masse |
| 2 | +5V | 5-V-Systemschiene |
| 3 | +3V3_EXT | absichtlich NC auf Rev. 0.5 |
| 4 | +3V3_DEVKIT | 3,3-V-Ausgang des DevKitC zum ORing |
| 5 | +3V3_SYS | geORte 3,3-V-Systemschiene |

Das Mainboard besitzt keinen eigenen USB- oder 5-V-Eingangsstecker. Zulässige Eingänge, Schutzbeschaltung, Stromgrenzen und das Verhalten bei zusätzlicher DevKit-USB-Versorgung richten sich nach der ORing-Power-Dokumentation.

### Modulslot und separate Sensoranschlüsse

Maßgeblich ist die Tabelle oben. AUX_GPIO1 = GPIO33 (J5.9), AUX_GPIO2 = GPIO13 (J5.10). Der Stecker GPIO6 führt GPIO4; der Stecker GPIO4 führt GPIO27. Die Anschlussnamen sind keine GPIO-Nummern.

### Steckbare I²C-Pull-ups

| Kappe | Widerstand | Leitung |
| --- | --- | --- |
| J1 | R1, 4,7 kΩ | I2C0_SCL |
| J2 | R2, 4,7 kΩ | I2C0_SDA |
| J3 | R3, 4,7 kΩ | I2C1_SCL |
| J4 | R4, 4,7 kΩ | I2C1_SDA |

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

## 6. Prüfungen ohne Versorgung

- ☐ Alle SMD- und THT-Lötstellen unter Vergrößerung geprüft.

- ☐ Kein niederohmiger Kurzschluss zwischen +5V und GND.

- ☐ Kein niederohmiger Kurzschluss zwischen +3V3_SYS und GND.

- ☐ U2 Pin 1 korrekt; keine Brücken zwischen SOIC-Pads.

- ☐ C1 liegt elektrisch zwischen +5V und GND.

- ☐ U2: A0, A1, A2 und WP haben Durchgang zu GND.

- ☐ J5 Pin 3 hat Durchgang zu GND; kein Kurzschluss zu +3V3_SYS.

- ☐ Alle JST-SH: Pin 1=GND, Pin 2=+3V3_SYS; keine Brücken zwischen 1-mm-Pads.

- ☐ Vierpolige ADC-/GPIO-JST-PH: Pin 1=GND, Pin 2=+5V, Pin 4=+3V3_SYS. RST1 und TP1 separat nach ihren zweipoligen Tabellen prüfen.

- ☐ J1-J4 sind ohne Kappen, sofern keine abweichende Assemblierung dokumentiert ist.

- ☐ U1 sitzt plan, ist korrekt orientiert und jede Castellation ist sichtbar benetzt.

- ☐ J5 und alle Sensorbuchsen stehen gerade und sind frei von Lötbrücken.

Widerstandsmessung: Halbleiter, Kondensatoren und das aufgelötete Power-Modul können zeitabhängige oder richtungsabhängige Messwerte verursachen. Auffällige Werte mit Polaritätswechsel und Vergleichsmessung bewerten; nicht allein aus einem einzelnen Ohmwert freigeben.

### 6.1 Zusätzliche Durchgangsprüfung für Revision 0.5

- ☐ J5.5 hat Durchgang zu I2C0_1.3 (SDA) und U3.33.

- ☐ J5.6 hat Durchgang zu I2C0_1.4 (SCL) und U3.36.

- ☐ Keine Lötbrücke zwischen J5.5 und J5.6; SDA/SCL nicht vertauscht.

- ☐ J5.9 hat Durchgang zu U3.8 (GPIO33); J5.10 zu U3.15 (GPIO13).

- ☐ GPIO4-Stecker, Pin 3, hat Durchgang zu U3.26 (GPIO4).

- ☐ C1.1 liegt an +5V, C1.2 an GND; C1 ist keine 3,3-V-Abblockung für U2.

Prüfung spannungsfrei und ohne eingesetztes DevKit, Tochterplatine oder Sensoren. U3-Pinnummern beziehen sich auf den 38-poligen DevKitC-Sockel, nicht auf die GPIO-Nummern.

## 7. Elektrische Erstprüfung

Grundregel: Erste Inbetriebnahme ohne ESP32-DevKitC, ohne Tochterplatine und ohne angeschlossene Sensoren. Nur eine externe 5-V-Quelle verwenden. Labornetzteil zunächst auf 5,0 V und etwa 100 mA Strombegrenzung einstellen. Die zulässigen Eingänge richten sich nach der ORing-Power-Dokumentation.

### 7.1 Versorgung ohne U3

| Schritt | Aktion / Erwartung |
| --- | --- |
| 1 | 5,0 V über den vorgesehenen Eingang des aufgelöteten ORing-Power-Moduls einspeisen. |
| 2 | Einschalten. Bei Strombegrenzung, Erwärmung oder Geruch sofort ausschalten. |
| 3 | +5V am Carrier, J5 Pin 4 und den vierpoligen ADC-/GPIO-JST-PH Pin 2 kontrollieren. |
| 4 | +3V3_SYS am Carrier, U2 Pin 8, allen JST-SH Pin 2 und vierpoligen ADC-/GPIO-JST-PH Pin 4 messen: ungefähr 3,3 V. |
| 5 | +3V3_DEVKIT darf ohne eingesetztes DevKit keine unerwartete Fremdspeisung zeigen. |
| 6 | Ruhestrom dokumentieren und mit einer bekannten guten Baugruppe vergleichen. |

### 7.2 Funktionsprüfung mit separatem ESP32-DevKitC

- ☐ Versorgung ausschalten und Restspannung abwarten.

- ☐ Das separate DevKitC ohne Reihenversatz in U3 einsetzen. USB-Ende und Antennenseite anhand der PCB-Markierung prüfen.

- ☐ Strombegrenzt einschalten und +3V3_SYS erneut kontrollieren.

- ☐ Serielle Ausgabe, Reset und Firmware-Start prüfen.

- ☐ Bei gestecktem J3 keine unabhängige USB-Versorgung am DevKit parallel zu J1 anschließen.
Nach erfolgreicher elektrischer Prüfung folgt die
[Geräte- und Netzwerkeinrichtung](../../firmware/configuration.md).
Board Identity und Modulzuordnung beschreibt zentral
[Hardware und Provisioning](../../firmware/provisioning.md).

## 8. Bus-, Sensor- und Modulprüfung

- ☐ I2C0 und I2C1 zunächst ohne externe Geräte prüfen; SDA/SCL müssen bei wirksamen Pull-ups HIGH sein.

- ☐ I2C-Scan auf I2C0: Mainboard-U2 muss auf 0x50 antworten.

- ☐ BoardIdentityRecord ab Adresse 0x00 lesen; bei leerem EEPROM nur Blank-Zustand erwarten.

- ☐ Board Identity auslesen. Für PCB 0.5 das [Profil](../../firmware/provisioning.md) `sense-uno-0.5-pcb0.5` prüfen (Familien-ID 1, Revision 0.5). Vorhandene gültige Daten erhalten. Nach dem Provisioning Identity und Portbelegung zurücklesen.

- ☐ Unbestückter Slot darf keine Antwort auf 0x52 erzeugen.

- ☐ Slot-A-Modul einzeln einsetzen: optionaler Modul-EEPROM muss auf 0x52 antworten.

- ☐ I2C0_1 bis I2C0_4 und I2C1_1 bis I2C1_4 jeweils mit einem bekannten Testgerät prüfen.

- ☐ ADC1 bis ADC4 mit definierten, zulässigen Testspannungen prüfen; ESP32-Grenzwerte einhalten.

- ☐ GPIO1-GPIO6 mit hochohmiger Testlast zunächst als Eingang prüfen, danach konfigurierte Ausgangsfunktion testen.

- ☐ Nach jedem Sensor oder Modul Stromaufnahme, +5V und +3V3_SYS erneut kontrollieren.

Module und Sensoren sicher einsetzen: Nur spannungsfrei stecken. Pin 1, Pigtail-Belegung, Bestückungsseite und mechanischen Überstand prüfen. Reihenversatz, falsche Pigtails oder Drehung können Versorgung und GPIOs kurzschließen.

## 9. Abschluss und Prüfstand

Die Profile für EnvNode 0.9.0 und Tester 0.18.0 sind noch nicht veröffentlicht. Firmware- und Testerversion im Protokoll festhalten.

Die physische Abnahme für Revision 0.5 steht aus. Trage die Messwerte für
die vorliegende Platine ein und kennzeichne ausgelassene Prüfungen.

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
| Gelesene Board Identity / Firmware / Tester | |
| Ruhestrom / +5V / +3V3_SYS | |

### Quellenstand

Der Vergleich der KiCad-Platinen 0.4 und 0.5 ergab dieselbe Netzzuordnung
für 173 Kombinationen aus Bauteilreferenz und Padnummer. Das bestätigt die
Belegung, ersetzt aber weder ERC und DRC noch die Prüfung der gefertigten Platine.

| Quelle | SHA-256 |
| --- | --- |
| EnvNode Sense Uno.kicad_pcb | `2108fcfae5395e54a236597f343bf48e372ed173faa88bacd904eb585fc95e7b` |
| EnvNode Sense Uno.kicad_sch | `86487f3d218bc11e63b8184f92082d2555d431417a04fb1c9c3e6c1ed0f45e8a` |
