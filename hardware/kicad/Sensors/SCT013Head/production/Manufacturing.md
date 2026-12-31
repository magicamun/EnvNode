# SCT013Head – Fertigungsstand 0.2.1

**30.12.2026 · Lokal und in der JLCPCB-Vorschau geprüft. Fertigungsfreigabe offen.**

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENP-00202 und ENK-00057 beziehen sich auf 0.2. Zuordnung für 0.2.1 vor Freigabe mit InvenTree abgleichen. |
| Upload | [SCT013Head_0.2.1.zip](SCT013Head_0.2.1.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 20,828 × 13,970 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Weiß gemäß [Farbkonvention](../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte und Nutzen | Castellated Holes = No. Einzelplatine hochladen. Wegen der kleinen Abmessungen Nutzenbildung, Fertigungsränder und Lieferform im Angebot prüfen. |
| Bestückung | **Nur Rückseite (Bottom)**, 6 Positionen, 3 Artikel |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Auswahl für die Vorbestückung

| Referenz | Anzahl | IPN | Hersteller und MPN | LCSC Part # |
| --- | ---: | --- | --- | --- |
| R1–R4 | 4 | ENP-00018 | Yageo RT1206BRD0710KL | C136889 |
| C1 | 1 | ENP-00044 | Kyocera 12061C103JAT2A | C5128370 |
| C2 | 1 | ENP-00007 | Samsung Electro-Mechanics CL31B106KAHNNNE | C14860 |

Die zuvor ausgewählten Artikel Panasonic C409062 und Kyocera AVX C2167988 waren beim Test nicht verfügbar. Die Ersatzartikel behalten die IPNs und die Spezifikationen bei (R1–R4 je 10 kΩ ±0,1 %, C2 10 µF, 25 V, X7R).

## Preisreferenz vom 30.12.2026

JLCPCB-Angebot für 20 rückseitig bestückte Platinen mit C136889 und C14860 für insgesamt **32,84 €** (gerundet 1,64 € pro Platine). J1 und ADC1 sind separat zu kalkulieren. Versand und Steuern wurden nicht gesondert erfasst.

## Kundenmontage

J1 und ADC1 bleiben für JLCPCB DNP. Beide THT-Bauteile von oben montieren.

| Referenz | Bauteil | Prüfung |
| --- | --- | --- |
| J1 | Lumberg 1503 09, ENP-00125 | J1.1 an VBIAS, J1.2 an R1.1, J1.3 offen. Kontaktbelegung mit unbelastetem Prüfstecker kontrollieren. |
| ADC1 | JST B4B-PH-K-S, ENP-00025 | Pin 1 GND, Pin 2 offen, Pin 3 ADC, Pin 4 +3,3 V. Freigängigkeit neben J1 und im Gehäuse prüfen. |

ADC1 hat ab 0.2.1 ein Raster von 2,00 mm. Die Bohrdaten von 0.2 mit 2,54 mm sind dafür ungeeignet. Siehe [Anschlussänderung](../README.md#anschlussänderung-021).

## Orientierung in der Vorschau

| Referenz | Blickrichtung | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| C1, R1 | Rückseite, lange Kante waagerecht | – | 270° | Senkrecht, unpolarisiert |
| C2, R2–R4 | Rückseite, lange Kante waagerecht | – | 90° | Senkrecht, unpolarisiert |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC, DRC und Schaltplanabgleich | Keine Fehler, Warnungen, offenen Verbindungen oder Schaltplanabweichungen. |
| Gerber und Bohrdaten | Vergleichsexport bis auf Zeitstempel identisch. Vier metallisierte Rundbohrungen für ADC1 und fünf metallisierte Langlöcher für J1. |
| BOM, CPL und Schablone | CSV-Dateien bytegleich zum Vergleichsexport. Sechs Mittelpunkte mit dem Layout abgeglichen. Zwölf Pastenöffnungen hinten, keine vorne. |
| Matching und Platzierung | Matching der aktualisierten BOM mit C136889 und C14860 bestätigt. Alle sechs Bauteile sitzen in der JLCPCB-Vorschau korrekt auf der Rückseite. |
| Fertigung, Passprobe und Funktion | Der Umbau von 0.1 wurde erfolgreich erprobt. Die gefertigte 0.2 ist noch unbestückt. Passprobe und Funktionstest der 0.2.1 stehen aus. |
