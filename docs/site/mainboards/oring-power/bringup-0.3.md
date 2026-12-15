---
title: ORing Power 0.3 – Aufbau und elektrische Prüfung
pdf:
  id: oring-power-0.3
  title: ORing Power
  subtitle: Aufbau und elektrische Prüfung
  hardware_revision: '0.3'
  document_version: '1.0'
  document_date: '2026-12-15'
  source_document_date: '2026-12-15'
  status: CAD-Stand dokumentiert, physische Abnahme offen
---

# ORing Power 0.3 – Aufbau und elektrische Prüfung

Diese Anleitung gilt für **ORing Power 0.3** (Bausatz **ENK-00061**, Leerplatine **ENP-00207**). Vergleiche vor dem Löten den Revisionsaufdruck mit der Stückliste.

!!! warning "Vor der ersten Messung"
    J1 und Kontakt 2 liegen auf derselben 5-V-Leitung. Prüfe jede Quelle einzeln. Trenne die erste Quelle vollständig, bevor du den zweiten Eingang prüfst.

[Anleitung als PDF](../../assets/downloads/ORing_Power_Rev0.3_Anleitung.pdf){ .md-button }

## Platine erkennen

![ORing Power 0.3, Vorderseite](../../assets/board-views/oring-power-0.3/3d-front.png){ .hero-board-view }

Das 39 × 11 mm große Modul hat fünf metallisierte Randkontakte. Halte die Vorderseite so, dass Kontakt 5 oben in der Mitte liegt. Die beiden Dioden führen die Spannungen von Regler und DevKit auf diesen gemeinsamen Ausgang.

### Woran erkenne ich Revision 0.3?

| Merkmal | Funktion |
| --- | --- |
| J1 | Zweipoliger Eingang für externe 5 V |
| U1 | Spannungsregler mit großer Massefahne |
| D1 und D2 | Entkopplung der beiden 3,3-V-Zweige |
| U2 | Fünf Randkontakte zum Träger |

Die Brücken für 5 V und die Systemspannung liegen auf dem Mainboard. Prüfe das Modul einzeln vor dem Einlöten. Danach sind die Randkontakte schwerer zugänglich.

## 1. Baugruppen und Teile

| Ref. | Anz. | Wert / Funktion | EnvNode-Part | Footprint / Hinweis |
| --- | --- | --- | --- | --- |
| PCB | 1 | ORing Power | ENP-00207 | Rev. 0.3 |
| C1, C5 | 2 | 100 nF | ENP-00006 | 1206 |
| C2 | 1 | 47 µF / 6,3 V | ENP-00179 | Al-Elko Ø 5 × 5,4 mm |
| C3 | 1 | 10 µF / 25 V | ENP-00007 | 1206, X7R |
| C4 | 1 | 47 µF / 10 V | ENP-00008 | Tantal, 3528-21 |
| D1, D2 | 2 | SS14 | ENP-00055 | SMA, Ring an Pad 1 |
| J1 | 1 | JST-PH, 2-polig | ENP-00119 | B2B-PH-SM4-TB |
| U1 | 1 | LM3940IMP-3.3/NOPB | ENP-00009 | SOT-223 |

U2 bezeichnet den Rand des Moduls. Dafür wird kein weiteres Bauteil benötigt.

### Kondensatoren unterscheiden

C2 und C4 haben beide 47 µF. Der Balken am Aluminium-Elko C2 kennzeichnet Minus, der am Tantal-Kondensator C4 Plus. Sortiere sie vor dem Löten getrennt.

C4 stabilisiert den Reglerausgang. Prüfe bei einem Ersatztyp die Vorgaben zum Serienwiderstand (ESR) im [Datenblatt des LM3940, Abschnitt 8.2.2.1](https://www.ti.com/lit/ds/symlink/lm3940.pdf).

## 2. Bestückungsplan

![ORing Power 0.3, Bestückungsdruck und Lötflächen von vorne](../../assets/board-views/oring-power-0.3/assembly-front.png){ .assembly-plan }

Alle Bauteile sitzen auf der Vorderseite. Vergleiche vor dem Löten die Markierungen für Pin 1 und die Polarität mit dem Plan.

Kontrolliere besonders C2 und C4. Die beiden Balken bezeichnen unterschiedliche Pole. Die Kathoden von D1 und D2 führen gemeinsam zu Kontakt 5.

## 3. Reihenfolge und Orientierung

1. Löte C1, C3 und C5. Prüfe mit der Lupe, ob beide Enden plan anliegen.
2. Richte U1 an den drei kleinen Pads aus. Fixiere einen Anschluss, kontrolliere die Lage und verlöte dann die übrigen Anschlüsse und die Massefahne.
3. Setze D1 und D2 mit dem Kathodenring an Pad 1. Kontrolliere die Verbindung von beiden Kathoden zu Kontakt 5.
4. Löte C4 mit dem Plusbalken an Pad 1 und C2 mit dem Minusstreifen an Pad 2.
5. Richte J1 plan aus. Verlöte die mechanischen Haltelaschen und beide Kontakte. Prüfe den freien Sitz des Gegensteckers.

### Regler und Eingang

| Anschluss | Netz | Gegenprobe |
| --- | --- | --- |
| J1.1 | GND | Kontakt 1 |
| J1.2 | +5V | Kontakt 2 |
| U1.1 | +5V | J1.2 |
| U1.2 und Fahne | GND | J1.1 |
| U1.3 | +3V3_EXT | Kontakt 4 |

Lass die fünf Halblochkontakte frei von überschüssigem Lot. Das Modul muss später flach auf dem Mainboard aufliegen.

## 4. Randkontakte und Diodentest

| U2 | Lage von vorn | Netz | Funktion |
| --- | --- | --- | --- |
| 1 | links oben | GND | Gemeinsame Masse |
| 2 | links unten | +5V | Mit J1.2 verbunden |
| 3 | rechts oben | +3V3_DEVKIT | Eingang über D2 |
| 4 | rechts unten | +3V3_EXT | Reglerausgang vor D1 |
| 5 | oben mittig | +3V3_SYS | Gemeinsamer Ausgang |

### Ohne Versorgung messen

Trenne alle Leitungen und warte, bis die Kondensatoren entladen sind. Prüfe die Verbindungen aus Kapitel 3 auf Durchgang. Miss dann jeden Kontakt 2 bis 5 gegen Masse. Ein kurzzeitig niedriger Widerstand kann beim Laden der Kondensatoren auftreten. Kläre einen bleibenden Kurzschluss vor dem Einschalten.

| Diodentest | Rot | Schwarz | Erwartung |
| --- | --- | --- | --- |
| D1 | 4 | 5 | Durchlass |
| D2 | 3 | 5 | Durchlass |

Vertausche die Prüfspitzen. Bei ähnlich niedrigen Messwerten in beiden Richtungen prüfe die Polung und suche nach Lötbrücken. Berücksichtige parallele Strompfade im bestückten Modul.

## 5. Beide Eingänge einzeln prüfen

!!! warning "Bei Erwärmung oder Strombegrenzung sofort abschalten"
    Verwende isolierte Messleitungen und sichere das Modul gegen Verrutschen. Kontakt 4 ist ein Reglerausgang. Speise dort keine Spannung ein.

### Externe Versorgung über J1

1. Lass das Modul vom Mainboard getrennt. Stelle am ausgeschalteten Labornetzteil 5,0 V und für die Leerlaufprüfung 100 mA Strombegrenzung ein.
2. Verbinde Minus mit J1.1 und Plus mit J1.2. Lass Kontakt 3 offen. Schalte ein.
3. Miss gegen Kontakt 1 zuerst an Kontakt 2 die Eingangsspannung, dann an Kontakt 4 etwa 3,3 V.
4. Miss Kontakt 5. Die Differenz zu Kontakt 4 entspricht der lastabhängigen Durchlassspannung von D1. Im Leerlauf kann sie sehr klein sein.
5. Schalte ab, ziehe J1 ab und prüfe auf Spannungsfreiheit.

### DevKit-Zweig über Kontakt 3

Nutze für diesen Test eine sichere Prüfvorrichtung. Verbinde Masse mit Kontakt 1 und geregelte, strombegrenzte 3,3 V mit Kontakt 3. J1 und Kontakt 2 bleiben frei. Miss Kontakt 5 gegen Masse und vergleiche mit Kontakt 3. Jetzt liegt D2 im Strompfad. Schalte wieder ab und entferne die Leitungen.

### Einbau

Richte alle fünf Kontakte auf dem spannungsfreien Träger aus. Fixiere zwei gegenüberliegende Pads, prüfe die Lage und verlöte alle Kontakte. Wiederhole die Durchgangsprüfung bei offenen Versorgungsbrücken des Mainboards.


## 6. Messprotokoll

**ORing Power 0.3 · ENK-00061 · ENP-00207**

| Prüfling | Eintrag |
| --- | --- |
| Seriennummer / Charge | |
| Datum und Prüfer | |
| Netzteil und Stromgrenze | |
| Messgerät / Prüfaufbau | |

| Prüfpunkt | Soll / Vergleich | Ist / Befund |
| --- | --- | --- |
| J1.2 / U2.2 | 5,0 V |  |
| U2.4 bei Versorgung über J1 | ca. 3,3 V |  |
| U2.5 über D1 | U2.4 abzüglich D1 |  |
| U2.5 über D2 | U2.3 abzüglich D2 |  |
| Stromaufnahme ohne Last | Messwert festhalten |  |

### Abschluss

- [ ] Sichtprüfung und Polung kontrolliert
- [ ] Messwerte und Abweichungen dokumentiert
- [ ] Nacharbeit abgeschlossen und betroffene Prüfungen wiederholt

**Ergebnis** □ bestanden □ Nacharbeit □ gesperrt

**Bemerkungen** ____________________________________________

**Unterschrift** _____________________________________________

Die Anleitung beschreibt den CAD-Stand. Die physische Abnahme steht aus.
