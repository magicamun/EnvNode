# RainDetectorController – Fertigungsstand 0.4.1

**30.12.2026 · Lokal und bei JLCPCB geprüft. Mechanische Passprobe und Fertigungsfreigabe offen.**

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENP-00138 und ENK-00006 beziehen sich noch auf 0.4. Die Zuordnung für 0.4.1 ist vor Freigabe in InvenTree zu klären. |
| Upload | [RainDetectorController_0.4.1.zip](RainDetectorController_0.4.1.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 62,12 × 54,52 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Lila gemäß [Farbkonvention](../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte und Nutzen | Castellated Holes = No. Einzelplatine ohne eigenen Nutzen hochladen. Fertigungsränder, Nutzenbildung und Lieferform im Angebot prüfen. |
| Vorbestückung | Nur Vorderseite (Top), 7 Positionen, 6 Artikel |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Preisreferenz vom 30.12.2026

JLCPCB-Angebot für die einseitig SMD-bestückte Controllerplatine. Sensor-Head und Teile zur Kundenmontage sind separat zu kalkulieren. Versand und Steuern wurden nicht gesondert erfasst.

| Losgröße | Gesamtpreis | Pro Platine (gerundet) |
| ---: | ---: | ---: |
| 5 | 37,51 € | 7,50 € |
| 20 | 63,61 € | 3,18 € |

## Auswahl für die Vorbestückung

| Referenz | Anzahl | IPN | Hersteller und MPN | LCSC Part # |
| --- | ---: | --- | --- | --- |
| C1 | 1 | ENP-00006 | KEMET C1206C104K1RACTU | C141183 |
| Q1 | 1 | ENP-00013 | Alpha & Omega Semiconductor AO3400A | C20917 |
| R1 | 1 | ENP-00017 | Yageo RC1206JR-07100RL | C113307 |
| R2, R4 | 2 | ENP-00016 | Yageo RT1206BRD07100KL | C728669 |
| R3 | 1 | ENP-00018 | Yageo RT1206BRD0710KL | C136889 |
| U1 | 1 | ENP-00020 | Renesas ICM7555IBAZ | C1539986 |

## Kundenmontage und Ausschlüsse

J1–J4 sind für die Fremdbestückung DNP. Die [Montagehinweise](../README.md#connector-update-041) beschreiben den Wechsel von 2,54 mm auf 2,00 mm bei J3 und J4. Wegen der geänderten Bohrbilder den Gerber-Satz von 0.4.1 verwenden.

| Referenz | Kundenmontage |
| --- | --- |
| J1, J2 | Zwei Buchsen ENP-00116 auf der Rückseite. Steckhöhe mit RainDetectorHead 0.2 prüfen. |
| J3, J4 | Zwei senkrechte JST PH B4B-PH-K-S (ENP-00025) auf der Vorderseite. Pin 1 GND, Pin 2 +5 V, Pin 3 HEATER_EN bei J3 bzw. RAIN_FREQ bei J4, Pin 4 +3,3 V. |

## Orientierung in der Vorschau

Blick von oben mit J3 links unten und J4 rechts unten. Die automatischen Winkelkorrekturen sind in der CPL enthalten.

| Referenz | Seite | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| Q1 | Top | – | 0° | Pin 1 (Gate) rechts unten, Pin 2 rechts oben, einzelner Drain-Anschluss links |
| U1 | Top | – | 270° | Pin 1 (GND) links oben |
| C1 | Top | – | 180° | Unpolarisiert, waagerecht |
| R1–R4 | Top | – | 0° | Unpolarisiert, waagerecht |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC, DRC und Schaltplanabgleich | Keine Fehler, Warnungen, offenen Verbindungen oder Schaltplanabweichungen nach Neufüllen der Zonen. |
| Gerber und Bohrdaten | 13 Dateien, 18 metallisierte und 4 nicht metallisierte Bohrungen. Vergleichsexport bis auf Zeitstempel identisch. |
| BOM, CPL und Schablone | Beide CSV-Dateien bytegleich zum Vergleichsexport. 7 Positionen auf der Vorderseite, 21 Pastenöffnungen oben, keine unten. |
| Matching und Platzierung | R3 wurde wegen Fehlbestand bei Panasonic C409062 erfolgreich durch Yageo C136889 ersetzt. Beide gehören zu ENP-00018 (10 kΩ, 0,1 %, 1206). Matching der aktualisierten BOM bestätigt. Q1 und U1 sitzen in der JLCPCB-Vorschau in der angegebenen Sollausrichtung. |
| Passprobe und Funktion | Offen. Stecker und Kabel im Gehäuse prüfen, anschließend mit Head 0.2 die Heizungssteuerung und Frequenzmessung testen. |

Für die Freigabe gilt der [projektweite Fertigungsstandard](../../../Manufacturing_Convention.md).
