# EnvNode Sense Uno S3 – Fertigungsstand 0.1

**30.12.2026 · Lokal und in der JLCPCB-Vorschau geprüft. Fertigungsfreigabe offen.**

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENP-00210, Rev. 0.1. ENK-00064 bezeichnet das Selbstlötkit. Dieser Export gilt für die SMD-vorbestückte Variante. |
| Upload | [EnvNode_Sense_Uno_S3_0.1.zip](EnvNode_Sense_Uno_S3_0.1.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 113 × 93 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Grün gemäß [Farbkonvention](../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte | **Castellated Holes = No**. Die Halblöcher gehören zum separaten ORing-Modul. |
| Nutzen | Einzelplatine hochladen. Fertigungsränder, ggf. Nutzenbildung und Lieferform im Angebot prüfen. |
| Bestückung | Nur Vorderseite (Top), 18 Positionen, 6 Artikel. Die acht Qwiic-Stecker wegen ihres 1-mm-Rasters mitbestücken. |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Preisreferenz vom 30.12.2026

JLCPCB-Angebot für die einseitig SMD-bestückte Platine. ORing Power, DevKit und die übrigen Teile zur Kundenmontage sind separat zu kalkulieren. Versand und Steuern wurden nicht gesondert erfasst.

| Losgröße | Gesamtpreis | Pro Platine |
| ---: | ---: | ---: |
| 5 | 45,00 € | 9,00 € |
| 20 | 89,00 € | 4,45 € |

## Auswahl für die Vorbestückung

| Referenz | Anzahl | IPN | Hersteller und MPN | LCSC Part # |
| --- | ---: | --- | --- | --- |
| C1, C3 | 2 | ENP-00006 | KEMET C1206C104K1RACTU | C141183 |
| D1, D2 | 2 | ENP-00033 | Semtech Electronics Ltd. 1N4148W | C81598 |
| I2C0_1–I2C0_4, I2C1_1–I2C1_4 | 8 | ENP-00122 | JST BM04B-SRSS-TB(LF)(SN) | C160390 |
| R1–R4 | 4 | ENP-00005 | Vishay CRCW12064K70FKEA | C242482 |
| R5 | 1 | ENP-00222 | UNI-ROYAL 1206W4F1002T5E | C17902 |
| U2 | 1 | ENP-00102 | Microchip Technology 24LC32AT-I/SN | C615715 |

Bei D1/D2 bezeichnet `1206` den Handlötfootprint. Für C81598 im Gehäuse SOD-123 ist wie bei Flex Duo eine manuelle Bestätigung der abweichenden Bezeichnung zu erwarten. Artikelnummer prüfen und anschließend in der Vorschau die Anschlussüberdeckung und Polarität kontrollieren.

R5 benötigt 10 kΩ mit höchstens 5 % Toleranz. C17902 hat 1 %. Im Selbstlötkit bleibt ENP-00094 mit 5 %. U2 trägt den KiCad-Value `24LC32A-I/SN`. Die Gurtvariante heißt `24LC32AT-I/SN`.

## Kundenmontage und Ausschlüsse

Die 21 DNP-Positionen bleiben bei JLCPCB frei. Siehe [Bestückungsplan](../README.md#kit-assembly-for-01).

| Referenz | Kundenmontage |
| --- | --- |
| J1–J4, J6, J7 | Sechs zweipolige Stiftleisten aus ENP-00145 und sechs Jumper ENP-00101 |
| J5, ADC1–ADC4, GPIO1–GPIO6, RST1, TP1 | THT-Anschlüsse für Modul, ADC, GPIO, Reset und Testpunkt |
| U3 | Zwei 22-polige Buchsenleisten ENP-00211 im Reihenabstand von 22,86 mm montieren. Der Kunde stellt das ESP32-S3-DevKitC. |
| U1 | [ORing Power 0.3](../../../Power/ORing%20Power%200.3/production/Manufacturing.md) separat montieren. ENK-00061 als Baugruppenreferenz. Alle fünf Pads ohne Paste belassen. |

## Orientierung in der Vorschau

Blick von oben mit den acht Qwiic-Steckern am rechten Rand.

| Referenz | Seite | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| D1, D2 | Top | – | 90° | Beide Kathodenstreifen **unten** an Pad 1 |
| U2 | Top | – | 270° | Pin 1 links oben. Die automatische SOIC-Korrektur ist bereits enthalten. |
| Alle acht Qwiic-Stecker | Top | – | 0° | Pin 1 links unten, Kontaktreihe unten, Haltelaschen oben |
| C1, C3, R2–R5 | Top | – | 0° | Unpolarisiert, waagerecht |
| R1 | Top | – | 180° | Unpolarisiert, waagerecht |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC, DRC und Schaltplanabgleich | ERC ohne Meldungen. Nach Neufüllen der Zonen keine DRC-Fehler, offenen Verbindungen oder Schaltplanabweichungen. Eine Bibliothekswarnung an U1 wegen der lokal entfernten Pastenöffnungen. Nach Bibliotheksupdates erneut prüfen. |
| Gerber und Bohrdaten | 13 Dateien, 160 metallisierte und 6 nicht metallisierte Bohrungen. Vergleichsexport bis auf Zeitstempel identisch. |
| BOM, CPL und Schablone | 18 eindeutige Referenzen in beiden CSV-Dateien. Mittelpunkte mit dem Layout abgeglichen. 74 Pastenöffnungen oben, keine unten und keine an U1. |
| Matching und Platzierung | Matching und Platzierung bei JLCPCB bestätigt. D1/D2, U2 und die acht Qwiic-Buchsen entsprechen der Sollausrichtung. |
| Fertigung, Passprobe und Funktionsprüfung | Offen. Aufbau mit ORing Power 0.3 und [Inbetriebnahme](../README.md#current-revision-01) prüfen. |

Für die Freigabe gilt der [projektweite Fertigungsstandard](../../../Manufacturing_Convention.md).
