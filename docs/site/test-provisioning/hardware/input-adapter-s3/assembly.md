---
title: ESP32-S3 DevKitC Adapter 0.1 – Aufbau und elektrische Prüfung
pdf:
  id: input-adapter-s3-0.1
  title: ESP32-S3 DevKitC Adapter
  subtitle: Aufbau und elektrische Prüfung
  hardware_revision: '0.1'
  document_version: '1.0'
  document_date: '2026-12-15'
  source_document_date: '2026-12-15'
  status: CAD-Stand dokumentiert, physische Abnahme offen
---

# ESP32-S3 DevKitC Adapter 0.1 – Aufbau und elektrische Prüfung

Dieser Adapter verbindet den Test-Controller mit dem leeren ESP32-S3-Sockel eines Mainboards. Drei CD74HC4067M schalten **46 Messkontakte** auf die gemeinsame Messleitung COM. Davon liegen 44 an J3 und zwei am Referenzanschluss TP1.

**J3 wird von unten bestückt.** Die beiden Stiftleisten haben jeweils 22 Kontakte und einen Reihenabstand von 22,86 mm. Prüfe vor dem Löten den Sitz im spannungsfreien Referenzsockel.

!!! warning "Prüfling vollständig von der Versorgung trennen"
    Ziehe USB, externe Versorgung und Provisioning-Kabel ab. Entferne das DevKit. Prüfe die Spannungsfreiheit, bevor du den Adapter aufsteckst. Nur der Test-Controller darf später die Adapterelektronik versorgen.

**Softwarestand** · Für die 46 Messkontakte ist noch kein auswählbares S3-Profil dokumentiert. Das Classic-Profil 0.3 verwendet eine andere Kanalbelegung. Die Durchgangsprüfung kannst du ohne Firmware durchführen.

[Anleitung als PDF](../../../assets/downloads/ESP32_S3_DevKitC_Adapter_Rev0.1_Anleitung.pdf){ .md-button }

## Platine erkennen

![Vorderseite mit U4 bis U6](../../../assets/board-views/input-adapter-s3-0.1/3d-front.png){ .hero-paired-view }
![Rückseite mit den Lötflächen für J3](../../../assets/board-views/input-adapter-s3-0.1/3d-back.png){ .hero-paired-view }

**Links** siehst du die Vorderseite mit den drei Multiplexern, **rechts** die Steckseite zum Prüfling. Die Stiftleisten von J3 sind im 3D-Modell ausgespart. Ihre langen Enden zeigen später zum Prüfling.

### Orientierung auf der Vorderseite

Halte die Platine mit J1 unten und TP1 links unten. Das quadratische Pad oben links ist J3.1. Die Nummerierung läuft links abwärts und rechts wieder aufwärts.

| Bereich | Messkontakte | Multiplexer |
| --- | --- | --- |
| Oben | L01–L08 und R01–R08 | U4 |
| Mitte | L09–L16 und R09–R16 | U5 |
| Unten | L17–L22 und R17–R22 | U6 |
| TP1 | Beide Referenzleitungen des Prüflings | U6 |

Der Reihenabstand ist das Maß zwischen den Mittellinien der beiden Stiftleisten. Die äußere Breite des DevKits ist dafür unerheblich.

## 1. Teile und Vorbereitung

Bausatz **ENK-00065** · Adapterplatine **ENP-00212** · Revision **0.1**

| Ref. | Anz. | Wert / Funktion | EnvNode-Part | Footprint / Hinweis |
| --- | --- | --- | --- | --- |
| PCB | 1 | Adapter 0.1 | ENP-00212 | 44 Sockelkontakte |
| C1–C3 | 3 | 100 nF | ENP-00006 | X7R, 1206 |
| U4–U6 | 3 | CD74HC4067M | ENP-00153 | SOIC-24W, HC |
| J1 | 1 | Wannenstecker | ENP-00147 | WSL 10G, 2×5 |
| TP1 | 1 | JST-PH, 2-polig | ENP-00012 | B2B-PH-K, senkrecht |
| J3 | 44 | Stiftkontakte | ENP-00145 | 2 × 1×22, gerade |

### Stiftleisten vorbereiten

ENP-00145 zählt einzelne Kontaktpositionen. Trenne zwei gerade Leisten mit je 22 Stiften ab. Entferne Grate und kontrolliere, ob alle Stifte parallel stehen. Zwischen erstem und letztem Stift einer Reihe liegen 21 Rasterabstände, also 53,34 mm.

### Für die Prüfung bereitlegen

- Maßhaltiger Sockel mit 22,86 mm Reihenabstand und 2,54 mm Raster
- Multimeter mit Durchgangs- und Diodentest sowie feine Prüfspitzen
- Zehnpoliges IDC-Kabel für J1 und zweipoliges Referenzkabel für TP1
- Test-Controller mit passender Diagnosefunktion für die aktive Prüfung

Prüfe beide Kabel vor dem Einsatz einzeln. Bei TP1 müssen Pin 1 und Pin 2 jeweils am gleichen Pin des Gegensteckers ankommen. Die Aderfarbe allein reicht zur Zuordnung nicht aus.

## 2. Bestückungsplan der Vorderseite

![Blick auf F.Cu, J1 unten und TP1 links](../../../assets/board-views/input-adapter-s3-0.1/assembly-front.png){ .assembly-plan }

[Plan der Vorderseite als PNG](../../../assets/board-views/input-adapter-s3-0.1/assembly-front.png){ .md-button }

C1, C2 und C3 sitzen jeweils oberhalb des zugehörigen Multiplexers. Pin 1 von U4, U5 und U6 liegt jeweils oben links. Prüfe vor dem Löten die Kerbe oder den Punkt am Gehäuse. J1 und TP1 sitzen unten an der Platinenkante.

## 3. Bestückungsplan der Rückseite

![Blick auf B.Cu, Stiftleisten J3 zum Prüfling](../../../assets/board-views/input-adapter-s3-0.1/assembly-back.png){ .assembly-plan }

[Plan der Rückseite als PNG](../../../assets/board-views/input-adapter-s3-0.1/assembly-back.png){ .md-button }

Drehe die Platine um die Längsachse. J1 bleibt unten, TP1 ist jetzt rechts unten. Das quadratische Pad J3.1 liegt **rechts oben**. Stecke beide Stiftleisten von dieser Seite ein. Die Kunststoffleisten liegen auf der Rückseite auf, die kurzen Lötenden ragen zur Vorderseite heraus.

## 4. Löten und Passprobe

### Vorderseite bestücken

1. Löte C1 bis C3. Prüfe unter Vergrößerung, dass beide Enden jeder Keramik sauber auf den Pads aufliegen.
2. Richte U4, U5 und U6 an Pin 1 aus. Fixiere jeweils zwei diagonal gegenüberliegende Pins. Kontrolliere die Lage aller 24 Anschlüsse und löte erst dann die übrigen Pins.
3. Setze J1 passend zum Bestückungsdruck ein. Vergleiche die Kodiernase mit dem späteren IDC-Kabel und prüfe die Markierung für Pin 1.
4. Löte die zweipolige JST-PH-Buchse an TP1 plan ein. Kontrolliere, dass der Gegenstecker frei zugänglich bleibt.

### J3 in einer Lehre ausrichten

1. Setze die langen Stiftenden in zwei parallele Buchsenreihen mit **22,86 mm** Abstand. Verwende eine separate Lehre, damit beim Löten keine Wärme in den Prüfling gelangt.
2. Lege die Adapterplatine mit der Rückseite auf die Kunststoffleisten. Jeder Stift muss ohne seitliche Spannung durch sein Loch passen.
3. Hefte auf der Vorderseite pro Reihe die beiden äußeren Kontakte an. Nimm die Platine gerade aus der Lehre und prüfe die Parallelität.
4. Prüfe den Sitz am ausgeschalteten Mainboard mit ausgebautem DevKit. Beide Reihen müssen gleichzeitig greifen. Prüfe an beiden Enden, dass kein Kontakt um eine Position versetzt ist.
5. Ziehe den Adapter ab, löte die übrigen Kontakte und kontrolliere alle Lötstellen. Wiederhole die Passprobe.

!!! warning "Bei Widerstand abbrechen"
    Prüfe Reihenabstand, Pinzahl, Ausrichtung und mögliche Kollisionen mit Bauteilen des Mainboards. Ein auf 25,40 mm ausgelegter Classic-Sockel eignet sich nicht als Lehre.

## 5. Controller und Referenzkabel

Verbinde J1 am Adapter über ein gerades IDC-Kabel mit J8 am [Test-Controller](../test-controller/index.md). Die Pinzahlen stimmen an beiden Enden überein. Prüfe vor dem Einstecken Pin 1 an beiden Wannensteckern.

| J1 / J8 | Signal | Ziel am Adapter |
| --- | --- | --- |
| 1 | 3V3_SYS | U4–U6 Pin 24 |
| 2 | GND | U4–U6 Pin 12 |
| 3 | IN_EN1 | U4 Pin 15 |
| 4 | IN_S3 | U4–U6 Pin 13 |
| 5 | IN_EN2 | U5 Pin 15 |
| 6 | IN_S2 | U4–U6 Pin 14 |
| 7 | IN_EN3 | U6 Pin 15 |
| 8 | IN_S1 | U4–U6 Pin 11 |
| 9 | COM | U4–U6 Pin 1 |
| 10 | IN_S0 | U4–U6 Pin 10 |

### TP1 separat prüfen

| Adapter | Messnetz | Multiplexer | Sense Uno S3 0.1 |
| --- | --- | --- | --- |
| TP1.1 | MB_GND | U6 I15, Pin 16 | TP1.1, Kathode D1 |
| TP1.2 | MB_3V3_SYS | U6 I0, Pin 9 | TP1.2, Kathode D2 |

Beide Leitungen führen beim Sense Uno S3 über Testdioden. Halte die Messpfade von J1.1 und J1.2 getrennt. Verbinde das Referenzkabel am Mainboard mit **TP1**. Die mechanisch ähnliche Buchse RST1 führt zum Reset-Eingang.

## 6. Alle 44 Sockelkontakte prüfen

Lies die Tabelle von der Vorderseite mit J1 unten. Jede Zeile beschreibt zwei gegenüberliegende Kontakte. In den Spalten „Kanal / Pin“ steht zuerst der geschaltete Eingang und danach die physische Pinnummer am IC.

| Links | J3 | Kanal / Pin | IC | Kanal / Pin | J3 | Rechts |
| --- | --- | --- | --- | --- | --- | --- |
| L01 | 1 | I7 / 2 | U4 | I8 / 23 | 44 | R01 |
| L02 | 2 | I6 / 3 | U4 | I9 / 22 | 43 | R02 |
| L03 | 3 | I5 / 4 | U4 | I10 / 21 | 42 | R03 |
| L04 | 4 | I4 / 5 | U4 | I11 / 20 | 41 | R04 |
| L05 | 5 | I3 / 6 | U4 | I12 / 19 | 40 | R05 |
| L06 | 6 | I2 / 7 | U4 | I13 / 18 | 39 | R06 |
| L07 | 7 | I1 / 8 | U4 | I14 / 17 | 38 | R07 |
| L08 | 8 | I0 / 9 | U4 | I15 / 16 | 37 | R08 |
| L09 | 9 | I7 / 2 | U5 | I8 / 23 | 36 | R09 |
| L10 | 10 | I6 / 3 | U5 | I9 / 22 | 35 | R10 |
| L11 | 11 | I5 / 4 | U5 | I10 / 21 | 34 | R11 |
| L12 | 12 | I4 / 5 | U5 | I11 / 20 | 33 | R12 |
| L13 | 13 | I3 / 6 | U5 | I12 / 19 | 32 | R13 |
| L14 | 14 | I2 / 7 | U5 | I13 / 18 | 31 | R14 |
| L15 | 15 | I1 / 8 | U5 | I14 / 17 | 30 | R15 |
| L16 | 16 | I0 / 9 | U5 | I15 / 16 | 29 | R16 |
| L17 | 17 | I7 / 2 | U6 | I8 / 23 | 28 | R17 |
| L18 | 18 | I6 / 3 | U6 | I9 / 22 | 27 | R18 |
| L19 | 19 | I5 / 4 | U6 | I10 / 21 | 26 | R19 |
| L20 | 20 | I4 / 5 | U6 | I11 / 20 | 25 | R20 |
| L21 | 21 | I3 / 6 | U6 | I12 / 19 | 24 | R21 |
| L22 | 22 | I2 / 7 | U6 | I13 / 18 | 23 | R22 |

**Beispiel** · Für L22 misst du von J3.22 zu U6 Pin 7. Der gegenüberliegende Kontakt R22 führt von J3.23 zu U6 Pin 18. Die Eingänge I1 und I14 von U6 bleiben frei. Die beiden TP1-Kanäle stehen in Kapitel 5.

## 7. Prüfung ohne Versorgung

Trenne J1 und TP1 und ziehe den Adapter vom Prüfling ab. Verwende für die Durchgangsprüfung die Lötstellen auf der Vorderseite. Prüfe anschließend zusätzlich die langen Stiftenden, damit auch fehlerhafte Lötverbindungen an J3 auffallen.

### Versorgung und Steuerleitungen

| Messung | Erwartung |
| --- | --- |
| J1.1 gegen J1.2 | Kein bleibender Kurzschluss |
| C1–C3 | Je eine Seite an 3V3_SYS und an GND |
| J1.9 zu Pin 1 aller drei ICs | Gemeinsame COM-Leitung |
| J1.3, 5 und 7 | Jeweils nur der zugehörige Pin 15 |
| J1.4, 6, 8 und 10 | Gleiche Adressleitung an allen drei ICs |

### Kontakte einzeln durchmessen

1. Setze eine Prüfspitze an J3.1 und die zweite an U4 Pin 2. Prüfe den Durchgang. Kontrolliere anschließend die Nachbarpins auf Lötbrücken.
2. Wechsle zur gegenüberliegenden Seite. J3.44 muss ausschließlich den vorgesehenen Eingang an U4 Pin 23 erreichen.
3. Arbeite die Tabelle in Kapitel 6 zeilenweise ab. Halte jeden abweichenden Kontakt mit J3-Nummer und IC-Pin fest.
4. Miss beide TP1-Pfade nach Kapitel 5. Prüfe, dass sie weder miteinander noch direkt mit der Versorgung des Adapters verbunden sind.

!!! note "Messgrenze bei ausgeschaltetem Adapter"
    Der passive Test endet jeweils am Eingang des Multiplexers. Die Verbindung von diesem Eingang bis COM lässt sich erst mit versorgtem und gezielt eingeschaltetem Multiplexer prüfen.

## 8. Aktive Prüfung am Test-Controller

Führe diesen Abschnitt erst durch, wenn die Diagnose alle drei Multiplexer und ihre Adressen einzeln ansteuern kann. Der dokumentierte [Profilstand](../../commissioning/hardwareprofile.md) enthält bislang kein auswählbares Profil für diesen S3-Adapter. Vermerke fehlende Prüfschritte als offen.

### Ohne Mainboard beginnen

1. Verbinde J1 mit J8 am ausgeschalteten Controller. J3 und TP1 bleiben frei. Schalte die Versorgung strombegrenzt ein.
2. Miss an jedem IC Pin 24 gegen Pin 12. Erwartet werden etwa 3,3 V. Schalte bei starker Erwärmung oder unerwarteter Strombegrenzung sofort ab.
3. Prüfe den Ruhezustand. Bei HIGH an allen drei Freigabeeingängen ist kein Multiplexer aktiv. Alle drei Ausgänge liegen gemeinsam an J1.9.
4. Stelle bei gesperrten Multiplexern die Adresse ein. S0 ist das niederwertigste Bit. Ziehe nur die Freigabe des gewünschten ICs auf LOW. Sperre ihn wieder, bevor du den nächsten auswählst.

### Erste Prüfschleifen

Verwende einen bekannten Prüfpfad des Controllers. Vergleiche den Messwert am ausgewählten Eingang mit dem Wert bei gesperrtem Multiplexer. Prüfe auch einen benachbarten Kanal auf unerwünschte Verbindung.

| Kontakt | Freigabe auf LOW | Kanal | S3 S2 S1 S0 |
| --- | --- | --- | --- |
| J3.1 | IN_EN1 | I7 | 0 1 1 1 |
| J3.36 | IN_EN2 | I8 | 1 0 0 0 |
| J3.22 | IN_EN3 | I2 | 0 0 1 0 |
| TP1.1 | IN_EN3 | I15 | 1 1 1 1 |
| TP1.2 | IN_EN3 | I0 | 0 0 0 0 |

Wiederhole den Vergleich für alle 46 Kontakte. Die fünf Beispiele allein reichen für eine vollständige Abnahme nicht aus.

## 9. Einsatz am Sense Uno S3

### Kontaktieren

1. Schalte den Controller aus. Trenne am Sense Uno S3 sämtliche Quellen einschließlich USB und Provisioning. Entferne das DevKit und prüfe auf Spannungsfreiheit.
2. Richte J3.1 auf Pin 1 von U3 aus. Kontrolliere beide Reihen an den Enden. Drücke den Adapter gleichmäßig und ohne Verkanten ein.
3. Verbinde TP1 am Adapter mit TP1 am Mainboard. Prüfe die Zuordnung beider Adern. Lass RST1 frei.
4. Schalte den Controller erst ein, wenn der Adapter korrekt sitzt und ein passendes Prüfverfahren für das Mainboard bereitsteht. Trenne vor dem Abziehen wieder die Versorgung.

### Fehlersuche

| Beobachtung | Gezielte Gegenprobe |
| --- | --- |
| Alle Kanäle bleiben offen | J1.1 und J1.2 messen, J1.9 bis zu den drei COM-Pins verfolgen |
| Ein ganzer Block fehlt | Pin 15 und Versorgung des betreffenden ICs prüfen |
| Regelmäßig falsche Kanäle | Adressbits an J1.10, 8, 6 und 4 in dieser Reihenfolge prüfen |
| Linke und rechte Reihe vertauscht | Blickrichtung und quadratisches Pad J3.1 kontrollieren |
| L22 oder R22 fehlt | U6 I2 und I13 prüfen. I1 und I14 bleiben frei |
| Nur TP1 fällt aus | Kabelbelegung, Steckplatz und Durchlassrichtung der Dioden kontrollieren |

### Diodenpfade getrennt prüfen

Ziehe den Adapter für den Diodentest ab. Am spannungsfreien Sense Uno S3 liegt die schwarze Prüfspitze für D1 an TP1.1, die rote an Mainboard-GND. Für D2 liegt Schwarz an TP1.2 und Rot an +3V3_SYS des Mainboards. Vergleiche jeweils mit der umgekehrten Richtung.

## 10. Messprotokoll

**ESP32-S3 DevKitC Adapter 0.1** · ENK-00065 · ENP-00212

| Prüfaufbau | Eintrag |
| --- | --- |
| Adapter / Seriennummer | |
| Datum / Prüfer | |
| Controller / Firmware / Profil | |
| Referenzplatine / Revision | |

| Prüfpunkt | Soll | Ergebnis |
| --- | --- | --- |
| Maß und Passprobe J3 | 22,86 mm, kein Versatz | |
| Versorgung U4 / U5 / U6 | Je ca. 3,3 V | |
| Ruhestrom ohne Prüfling | Messwert dokumentieren | |
| U4 · L01–08 und R01–08 | 16 von 16 | |
| U5 · L09–16 und R09–16 | 16 von 16 | |
| U6 · L17–22 und R17–22 | 12 von 12 | |
| U6 · TP1.1 und TP1.2 | 2 von 2 | |
| Aktiver Vergleich an COM | 46 von 46, Trennung geprüft | |

### Abweichungen und Nachprüfung

| Kontakt / IC | Befund | Nachprüfung |
| --- | --- | --- |
| | | |
| | | |
| | | |

**Ergebnis** □ vollständig geprüft □ Prüfung offen □ Nacharbeit

**Unterschrift** _____________________________________________

CAD-Grundlage ist der Stand cae2332. Passprobe und elektrische Abnahme am gefertigten Adapter stehen aus.
