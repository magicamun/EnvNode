# RainDetectorHead – Fertigungsstand 0.2

**30.12.2026 · Lokal und in der JLCPCB-Vorschau geprüft. Fertigungsfreigabe offen.**

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENP-00139, Rev. 0.2. ENK-00030 ist das Selbstlötkit. Dieser Export gilt für die SMD-vorbestückte Variante. |
| Upload | [RainDetectorHead_0.2.zip](RainDetectorHead_0.2.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 62,12 × 54,52 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Weiß gemäß [Farbkonvention](../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte und Nutzen | Castellated Holes = No. Einzelplatine hochladen. Fertigungsränder, Nutzenbildung und Lieferform im Angebot prüfen. |
| Bestückung | **Nur Rückseite (Bottom)**, 20 Positionen, 1 Artikel |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Preisreferenz vom 30.12.2026

JLCPCB-Angebot für 20 rückseitig bestückte Sensorplatinen mit je 20 Heizwiderständen für insgesamt **27,00 €** (1,35 € pro Platine). Stiftleisten und Controller sind separat zu kalkulieren. Versand und Steuern wurden nicht gesondert erfasst.

## Sensorfläche und Via-Verschluss

C1 ist die Kupferelektrode auf der Vorderseite. Die lokale Regel in
[RainDetectorHead.kicad_dru](../RainDetectorHead.kicad_dru) erlaubt 0,10 mm Abstand
nur innerhalb von C1. Die Sensorfläche vollständig mit Lötstoppmaske bedecken.

Für beide Vias mit 0,30 mm Bohrung sind auf der Sensorseite Plugging und
Tenting vorgesehen (Ziel Typ IV-a). Vor Fertigungsfreigabe mit JLCPCB klären,
wie der einseitige Verschluss bestellt und gegen Wassereintritt geprüft wird.
Die geschlossene Vorderseitenmaske im Gerber belegt allein keinen dichten
Verschluss. Siehe [Fertigungshinweise](../README.md#sensor-and-fabrication).

## Bestückung und Kundenmontage

| Referenz | Artikel | Montage |
| --- | --- | --- |
| R1–R20 | ENP-00115, Yageo RC1206FR-0715RL, C137386 | 20 Heizwiderstände, 15 Ω ±1 %, 1206, je 250 mW, rückseitig vorbestücken |
| J1, J2 | ENP-00111 | DNP für JLCPCB. Kunde trennt zwei 2×2-Stiftleisten aus einer 2×10-Leiste und lötet sie auf der Rückseite von Hand an. Beide ohne Paste. |
| C1 | Bestandteil der Leiterplatte | Aus BOM und CPL ausgeschlossen |

## Orientierung in der Vorschau

| Referenz | Seite und Blickrichtung | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| R1–R20 | Blick auf die Rückseite, lange Platinenkante waagerecht | – | 270° | Fünf Spalten mit je vier senkrechten Widerständen, unpolarisiert |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC, DRC und Schaltplanabgleich | Mit lokaler Bibliothek und Elektrodenregel keine Fehler, offenen Verbindungen oder Schaltplanabweichungen. Zwei Bibliothekswarnungen an J1/J2 wegen lokal entfernter Pastenöffnungen. Nach Bibliotheksupdates erneut prüfen. |
| Gerber und Bohrdaten | Vergleichsexport bis auf Zeitstempel identisch. Zwei metallisierte Vias und vier nicht metallisierte Montagebohrungen. Vorderseitenmaske nur an H1–H4 geöffnet. |
| BOM, CPL und Schablone | CSV-Dateien bytegleich zum Vergleichsexport. R1–R20 je einmal, Mittelpunkte mit dem Layout abgeglichen. 40 Pastenöffnungen hinten, keine vorne. |
| Matching und Platzierung | Matching bestätigt. Alle 20 Widerstände (C137386) sitzen in der JLCPCB-Vorschau korrekt auf der Rückseite. |
| Vias | Tenting beider Vias bei JLCPCB bestätigt. Plugging und Dichtheit bleiben offen. |
| Fertigung, Passprobe und Funktion | Offen. Via-Verschluss, Gehäusedichtung, Steckhöhe und Befestigung mit Controller 0.4.1 prüfen. Anschließend Heizung und Sensorfunktion testen. |
