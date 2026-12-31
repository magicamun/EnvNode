# EnvNode Flex Duo – Fertigungsstand 0.12.0

**30.12.2026 · Lokal geprüft. Alle sechs Artikel nach manueller Auswahl zugeordnet. Automatisches Matching der aktualisierten BOM und Fertigungsfreigabe offen.**

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENP-00209, Rev. 0.12.0. ENK-00063 ist das Selbstlötkit. Dieser Export beschreibt die SMD-vorbestückte Variante. |
| Upload | [EnvNode_Flex_Duo_0.12.0.zip](EnvNode_Flex_Duo_0.12.0.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Einzelplatine | 130 × 68 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm laut KiCad |
| Lötstoppmaske und Oberfläche | Grün gemäß [Farbkonvention](../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte | **Castellated Holes = No**. Die Halblöcher gehören zum separaten ORing-Modul. Auf dem Mainboard liegen nur dessen Anschlussflächen. |
| Nutzen und Lieferform | Einzelplatine hochladen. Kein eigener Nutzen. Fertigungsränder, ggf. Nutzenbildung und Lieferform im Angebot prüfen. |
| Bestückung | Nur Vorderseite (Top), 15 Positionen, 6 Artikel. Die vier Qwiic-Stecker wegen ihres 1-mm-Rasters mitbestücken. |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Preisreferenz vom 30.12.2026

JLCPCB-Angebot für die Platine mit einseitiger SMD-Bestückung. Separates ORing-Modul, DevKit und Teile zur Kundenmontage sind nicht enthalten. Versand und Steuern wurden nicht separat erfasst.

| Losgröße | Gesamtpreis | Pro Platine |
| ---: | ---: | ---: |
| 5 | 40,00 € | 8,00 € |
| 20 | 72,00 € | 3,60 € |

## Auswahl für die Vorbestückung

| Referenz | Anzahl | IPN | Hersteller und MPN | LCSC Part # |
| --- | ---: | --- | --- | --- |
| C1, C2 | 2 | ENP-00006 | KEMET C1206C104K1RACTU | C141183 |
| D1, D2 | 2 | ENP-00033 | Semtech Electronics Ltd. 1N4148W | C81598 |
| J1–J4 | 4 | ENP-00122 | JST BM04B-SRSS-TB(LF)(SN) | C160390 |
| R1, R2 | 2 | ENP-00222 | UNI-ROYAL 1206W4F1002T5E | C17902 |
| R3–R6 | 4 | ENP-00005 | Vishay CRCW12064K70FKEA | C242482 |
| U1 | 1 | ENP-00102 | Microchip Technology 24LC32AT-I/SN | C615715 |

**Beim Matching beachten**

- Bei D1 und D2 bezeichnet `1206` den KiCad-Handlötfootprint. JLCPCB meldet für das Gehäuse SOD-123 von C81598 eine abweichende Bezeichnung. Den Handlötfootprint für die Selbstlötvariante beibehalten. Bei jedem Upload C81598 prüfen und die **Footprint-Abweichung manuell bestätigen**. Anschließend in der Vorschau kontrollieren, dass beide Anschlüsse auf den Pads liegen und beide Kathodenstreifen nach rechts zeigen.
- R1 und R2 benötigen 10 kΩ mit höchstens 5 % Toleranz. Der BOM-Kommentar `10k 5%` gibt die Anforderung an. Für PCBA wird C17902 mit 1 % eingesetzt. ENK-00063 enthält weiterhin ENP-00094 mit 5 %.
- Bei U1 ist `24LC32A-I/SN` der KiCad-Value. Der ausgewählte Gurtartikel trägt die MPN `24LC32AT-I/SN`.

## Kundenmontage und Ausschlüsse

DNP gilt hier für die Fremdbestückung. Die folgenden 14 Positionen bleiben
bei JLCPCB frei. Den vollständigen Lieferumfang beschreibt der
[Bestückungsplan](../README.md#kit-assembly-for-0120).

| Referenz | Kundenmontage |
| --- | --- |
| J5–J8, J11, J12 | Sechs zweipolige Stiftleisten aus ENP-00145 und sechs Jumper ENP-00101 |
| J9, J10 | Zwei Modulbuchsen ENP-00109 |
| ADC1, ADC2, RST1, TP1 | Zweimal ENP-00025, RST1 ENP-00132 und TP1 ENP-00012 |
| U2 | Zwei ENP-00004 auf je 19 Positionen kürzen. Der Kunde stellt das ESP32-DevKitC. |
| U3 | [ORing Power 0.3](../../../Power/ORing%20Power%200.3/production/Manufacturing.md) separat montieren. ENK-00061 als Baugruppenreferenz. Alle fünf Pads ohne Paste belassen. |

H1–H8 und NT1/NT2 sind Leiterplattenstrukturen. Sie gehören weder in die
PCBA-BOM noch in die CPL. NT1 auf der Rückseite erfordert keine Bestückung.

## Orientierung in der Vorschau

Blick von oben, Slot A (J9) rechts, Slot B (J10) links und U3 unten.
Der Toolkit-Winkel für SOIC-8 ist bereits in der CPL enthalten. Vor einer
Korrektur die Markierung am Bauteil mit der tatsächlichen Padlage vergleichen.

| Referenz | Seite | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| U1 | Top | – | 270° | Pin 1 (A0) links oben. KiCad 0°, automatische Korrektur um 270°. |
| D1, D2 | Top | – | 180° | Beide Kathodenstreifen rechts an Pad 1 |
| J1–J4 | Top | – | 0° | Pin 1 links unten, Kontaktreihe unten, beide Haltelaschen oben, Steckrichtung senkrecht zur Platine |
| C1, C2, R1 | Top | – | 0° | Unpolarisiert, waagerecht |
| R2 | Top | – | 270° | Unpolarisiert, senkrecht |
| R3–R6 | Top | – | 180° | Unpolarisiert, waagerecht |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC, DRC und Schaltplanabgleich | ERC ohne aktive Befunde. Nach Neufüllen der Zonen keine DRC-Fehler, offenen Verbindungen oder Schaltplanabweichungen. Eine begründete Bibliothekswarnung an U3. |
| U3 | Die lokale Kopie von ORingPower_Carrier_Rev03 verzichtet auf fünf Pastenöffnungen. Das Wiedereinsetzen allein dieser Öffnungen beseitigte die Warnung in einer Prüfkopie. Nach Bibliotheksupdates den Ausschluss erneut prüfen. |
| Gerber und Bohrdaten | ZIP mit 13 Dateien geprüft. Abgerundete Außenkontur, 150 metallisierte und 8 nicht metallisierte Bohrungen. Vergleichsexport bis auf Zeitstempel identisch. |
| BOM, CPL und Schablone | Beide CSV-Dateien bytegleich zum Vergleichsexport. Alle 15 Referenzen genau einmal, Mittelpunkte und Seiten mit dem Layout abgeglichen. 52 Pastenöffnungen auf den erwarteten Pads oben, keine unten. |
| InvenTree | Alle sechs MPNs und LCSC-Nummern geprüft. Abweichung vom Selbstlötkit bei R1/R2 siehe oben. |
| Matching | Wegen Fehlbestand bei Diotec C212811 wurde C81598 manuell ausgewählt. Damit waren alle sechs Artikel zugeordnet. Beim nächsten Upload prüfen, ob JLCPCB C81598 aus der aktualisierten BOM automatisch übernimmt. |
| Platzierung | In der JLCPCB-Vorschau bestätigt sind U1 mit Pin 1 links oben und D1/D2 mit Kathoden rechts. Die Anschlüsse beider Dioden liegen in der Vorschau auf den Pads. J2 erscheint korrekt. J1, J3 und J4 noch einzeln prüfen. |
| Fertigung, Passprobe und Funktionsprüfung | Offen. Vor Freigabe den Aufbau mit ORing Power 0.3 und die [Inbetriebnahme](../README.md#current-revision-0120) prüfen. |

Für die Freigabe gilt der [projektweite Fertigungsstandard](../../../Manufacturing_Convention.md).
