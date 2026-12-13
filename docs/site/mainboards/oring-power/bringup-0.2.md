---
title: ORing Power Classic 0.2 – Aufbau und elektrische Prüfung
pdf:
  id: oring-0.2
  title: ORing Power Classic
  subtitle: Aufbau und elektrische Prüfung
  hardware_revision: '0.2'
  document_version: '1.2'
  document_date: '2026-12-13'
  source_document_date: '2026-12-13'
  status: Prototyp · praktische Verifikation offen
---

# ORing Power Classic 0.2

[Anleitung als PDF](../../assets/downloads/ORing_Power_Rev0.2_Anleitung.pdf){ .md-button }

Der Lötbausatz **ENK-00058** enthält die Platine **ENP-00204** mit Aufdruck 0.2 und 13 Einzelteile. J1 ist der einzige externe 5-V-Eingang. **J3 ist jetzt eine Stiftleiste.** Für Platinen mit USB-C gilt die [Anleitung 0.1.2](assembly.md).

### Prüfstand

KiCad meldete am 13.12.2026 keine ERC- oder DRC-Verstöße, offenen Verbindungen oder Abweichungen zwischen Schaltplan und PCB. Die folgenden Schritte beschreiben die noch ausstehende Prüfung am Prototyp.

### Vor dem ersten Einschalten

Das Modul zuerst einzeln prüfen. Erst danach auf das Mainboard löten. Alle Spannungen am Einzelmodul gegen U2.1 (GND) messen. Vor jedem Umstecken alle Quellen einschließlich DevKit-USB abziehen und Spannungsfreiheit prüfen.

| Prüfung | J3 links · +5V | J2 rechts · +3V3_SYS |
| --- | --- | --- |
| Einzelmodul, Trennung prüfen | offen | offen |
| Einzelmodul, Ausgänge prüfen | gesteckt | gesteckt |
| Passive Anschlussprüfung am Mainboard | offen | offen |
| Versorgungstest und Betrieb | gesteckt | gesteckt |

Blick auf die Bestückungsseite mit J1 unten links. Offen bedeutet, dass die Steckbrücke abgezogen ist. Jede Brücke verbindet nur die beiden Stifte ihrer eigenen Leiste.

## 1. Bestückung und Sichtprüfung

| Ref. | Anz. | Wert / Funktion | Artikel | Bauform |
| --- | --- | --- | --- | --- |
| C1, C5 | 2 | 100 nF X7R | ENP-00006 | 1206 |
| C2 | 1 | 47 µF, 6,3 V, Al-Elko | ENP-00179 | Ø 5 × 5,4 mm |
| C3 | 1 | 10 µF, 25 V, X7R | ENP-00007 | 1206 |
| C4 | 1 | 47 µF, 10 V, Tantal | ENP-00008 | EIA 3528-21 |
| D1, D2 | 2 | SS14 | ENP-00055 | SMA |
| U1 | 1 | LM3940IMP-3.3/NOPB | ENP-00009 | SOT-223 |
| J1 | 1 | JST-PH B2B-PH-SM4-TB | ENP-00119 | SMD, vertikal |
| J2, J3 | 2 | Harwin M20-8770242 | ENP-00203 | SMD 1×2, 2,54 mm, Pin1Right |
| Brücken | 2 | Steckbrücke mit Grifflasche | ENP-00101 | 2,54 mm |
| PCB | 1 | ORing Power Classic 0.2 | ENP-00204 | 5 metallisierte Halblöcher |

Die zehn Positionen ergeben 14 Teile. Die beiden schwarzen Steckbrücken liegen lose bei. U2 bezeichnet die fünf metallisierten Randkontakte der Platine.

### Lötfolge

1. Randkontakte auf vollständige Metallisierung prüfen. Zuerst C1, C3 und C5 bestücken.
2. D1 und D2 mit dem Kathodenring an Pad 1 ausrichten. Beide Kathoden führen zu J2.2.
3. U1 einsetzen. Pin 2 und die Kühlfahne liegen an GND. Lötstelle der Fahne kontrollieren.
4. Bei C4 kennzeichnet der Streifen den Pluspol, bei C2 den Minuspol. Bei beiden liegt Plus an Pad 1. C4 puffert den Reglerausgang vor D1, C2 den gemeinsamen Diodenausgang vor J2.
5. J1 einschließlich der beiden Haltepads verlöten. J2 und J3 auf der Oberseite ausrichten. Bei beiden Leisten liegt Pad 1 oben rechts, Pad 2 unten links. Je einen Fuß anheften, senkrechten Sitz prüfen, dann den zweiten Fuß verlöten.
6. Unter Vergrößerung auf Lotbrücken, offene Lötstellen und verdrehte Bauteile prüfen. Beide Steckbrücken abziehen.

## 2. Orientierung auf der Platine

### Unbestückte Vorderseite

![ENP-00204 mit den versetzten SMD-Pads für J3 links und J2 rechts](../../assets/images/oring-0.2/bare.png){ .testpoint-view }

Links liegen oben U2.2 (+5V) und unten U2.1 (GND). Rechts folgen von oben nach unten U2.5 (+3V3_SYS), U2.4 (+3V3_DEVKIT) und U2.3 (+3V3_EXT).

### Bestückte Vorderseite ohne Steckbrücken

![KiCad-Ansicht mit den Stiftleisten J3 und J2 sowie dem freien J1-Lötplatz](../../assets/images/oring-0.2/assembled.png){ .testpoint-view }

**J1 unten links unbedingt bestücken.** In der KiCad-Ansicht fehlt das Gehäusemodell. Die beiden Signalkontakte und die seitlichen Haltepads sind sichtbar. Die Rückseite bleibt unbestückt.

### Was die Jumper trennen

J3 verbindet J1 mit dem 5-V-Ausgang. Auch bei offenem J3 versorgt J1 den Regler U1. J2 verbindet den gemeinsamen Ausgang von D1 und D2 mit der Systemschiene. Bei offenem J2 können C1 und C2 weiterhin geladen sein.

GND, +3V3_EXT und +3V3_DEVKIT bleiben angeschlossen. Beide offenen Jumper trennen die zwei Ausgänge, bieten aber keine galvanische Trennung. Für die passive Prüfung müssen alle Betriebsversorgungen entfernt sein.

## 3. Einzelmodul prüfen

### Ohne Versorgung

Mit dem Multimeter die folgenden direkten Verbindungen prüfen. Die Nummer hinter dem Punkt bezeichnet das Pad. Bei offenen Jumpern darf zwischen den beiden Stiften derselben Leiste kein direkter Durchgang bestehen.

| Kontakt | Direkte Verbindung | Bedeutung |
| --- | --- | --- |
| U2.1 | J1.1, J1-Haltepads, U1.2 | GND |
| J3.1 | J1.2, U1.1 | +5V_EXT am Eingang |
| U2.2 | J3.2 | +5V zum Mainboard |
| U2.3 | U1.3, C4 Plus, D1 Anode | +3V3_EXT |
| U2.4 | D2 Anode | +3V3_DEVKIT |
| J2.2 | D1 und D2 Kathoden, C2 Plus | Gemeinsamer Diodenausgang |
| U2.5 | J2.1 | +3V3_SYS zum Mainboard |

Alle Versorgungsnetze auf dauerhaften Kurzschluss gegen GND prüfen. Kondensatoren können kurzzeitig den Durchgangsprüfer auslösen. Im Diodentest von U2.3 bzw. U2.4 nach J2.2 die Durchlassrichtung prüfen und mit umgekehrten Messspitzen vergleichen. Bei unklarer Zuordnung oder Kurzschluss nicht einschalten.

### Mit strombegrenztem Labornetzteil

Für das unbelastete Einzelmodul zunächst etwa 100 mA Strombegrenzung einstellen. Bei dauerhafter Strombegrenzung, unerwarteter Erwärmung oder falscher Polarität sofort abschalten. Zwischen den Zeilen die Quelle abziehen und Kondensatoren entladen lassen.

| Quelle und Brücken | Messung und Erwartung |
| --- | --- |
| 5,0 V an J1.2, Minus an J1.1, beide offen | J3.1 etwa 5 V, U2.3 etwa 3,3 V. J2.2 folgt U2.3 abzüglich des lastabhängigen Abfalls an D1. U2.2 und U2.5 sind getrennt. |
| J1 wie zuvor, beide gesteckt | U2.2 etwa 5 V. U2.5 folgt J2.2. U2.4 auf Rückspeisung prüfen. |
| J1 abgezogen, 3,3 V an U2.4, Minus an U2.1, beide gesteckt | U2.5 folgt U2.4 abzüglich des Abfalls an D2. U2.3 und J1.2 auf Rückspeisung prüfen. |

Ein offener Ausgang kann am hochohmigen Messgerät eine Restspannung zeigen. Bei Verdacht auf Rückspeisung die Spannung mit einer bekannten Prüflast erneut messen und Last sowie Strom dokumentieren. Keinen Ausgang mit dem Strommessgerät kurzschließen.

## 4. Montage und Prüfung am Mainboard

Der Carrier heißt auf Mini 0.10.0 und [Flex Duo 0.11.0](../flex-duo/assembly.md)
U2, auf [Sense Uno 0.5](../sense-uno/assembly.md) U1. Die Angaben U2.1 bis U2.5
in dieser Anleitung bezeichnen die Kontakte des ORing-Moduls.

### Passive Anschlussprüfung

1. Vor der Montage den [Anschlusstest](../../test-provisioning/operation/board-pruefung.md) mit dem Profil der jeweiligen Platine durchführen und das Ergebnis als Vergleich sichern. DevKit entfernen, alle Betriebsversorgungen trennen.
2. Tester abziehen. Beide Brücken entfernen. Modul probeweise auflegen und alle fünf Pads mit dem Carrier abgleichen. Nur bei freier Unterseite und korrekter Ausrichtung verlöten. Lötstellen und benachbarte Pads auf Kurzschluss prüfen.
3. DevKit-Adapter und TP1-Referenzkabel wieder anschließen. TP1.1 führt zu Eingang 40 (GND-Referenz), TP1.2 zu Eingang 39 (Systemreferenz). Beide sind Messeingänge. Über die Pigtails einspeisen.
4. Mit identischem Profil und denselben Anschlüssen erneut messen. Zusätzliche, fehlende oder unklare Pfade mit Quelle, Richtung und Eingang dokumentieren. Bei Abweichungen zuerst Jumperstellung und Lötstellen prüfen.

Am Mini bleibt U2.3 unbeschaltet. U2.4 führt zum DevKit-Pin 1. Der offene J2 trennt den gemeinsamen Diodenausgang von U2.5 und damit vom Weg zur Systemreferenz. Die gerichteten Pfade des Mainboards bleiben erhalten. Bis zum erfolgreichen Vergleich bleibt der Test vor der Montage maßgeblich.

### Versorgungstest

Tester und Referenzkabel vollständig abziehen. Spannungsfrei beide Brücken stecken. Zuerst ohne DevKit über J1 versorgen und +5V am Sockelpin 19 sowie +3V3_SYS am Modulanschluss prüfen. Abschalten, DevKit einsetzen und mit für den Gesamtaufbau geeigneter Strombegrenzung erneut prüfen. ESP32-Start und Versorgung unter Last dokumentieren. Bei gestecktem J3 keine unabhängige USB-5-V-Quelle am DevKit parallel zu J1 anschließen.

### Prüfprotokoll

Modul / Mainboard / Profil ____________________ Datum / Prüfer ____________________

| Prüfung | Messwerte, Bedingungen und Ergebnis |
| --- | --- |
| Sichtprüfung, Halblöcher, Freiraum und Lötbarkeit | |
| Einzelmodul über J1 und U2.4, Rückspeisung | |
| Anschlussprüfung vor und nach Montage | |
| +5V, +3V3_SYS und ESP32-Start | |
| Lastwechsel an U2.3 und U2.5 mit Oszilloskop, Temperatur von U1 | |
| Quellenübergang am Einzelmodul mit getrennten Quellen an J1 und U2.4, Minimum an U2.5 | |

Für den Quellenübergang beide Brücken vorab stecken. Die Quellen einzeln zu- und abschalten und U2.5 unter dokumentierter Last aufzeichnen. Offene Prüfpunkte und Abweichungen vor einer Freigabe bewerten.

[EnvNode-Lizenz](../../license.md)
