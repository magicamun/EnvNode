# ORing Power – Fertigungsstand 0.3

**Stand 30.12.2026 · Lokal geprüft, Fertigungsfreigabe offen.**
Die sieben Artikel wurden im Pilotauftrag erfolgreich zugeordnet. Die
abschließende Vorschau mit der korrigierten Positionsdatei steht noch aus.

## Bestelldaten

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENP-00207, ENK-00061. Hier wird die vollständig vorbestückte Variante beschrieben. |
| Bestücker und Werkzeuge | JLCPCB, KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Upload | [ORing_Power_0.3.zip](ORing_Power_0.3.zip), [bom.csv](bom.csv), [positions.csv](positions.csv) zusammen verwenden |
| Leiterplatte | 39 × 11 mm, 2 Kupferlagen, FR4, 1,6 mm, je 35 µm Kupfer laut KiCad |
| Lötstoppmaske und Oberfläche | Grün gemäß [Farbkonvention](../../../PCB_Color_Convention.md). Oberflächenfinish im Projekt nicht festgelegt, vor Bestellung bestätigen. |
| Halblochkontakte | **Castellated Holes = Yes**. Fünf metallisierte Randbohrungen mit 1,0 mm Durchmesser, je zwei links und rechts, eine oben. |
| Lieferformat | Einzelplatine hochladen. Im Pilotangebot war kein eigener Nutzen erforderlich. Fertigungsränder, Nutzenbildung und Vereinzelung vor Bestellung mit JLCPCB klären. |
| Bestückung | Nur Vorderseite (Top), 9 Positionen, 7 verschiedene Artikel, 22 Pastenöffnungen |
| Kundenmontage | Der Kunde lötet das fertige Modul auf die Trägerplatine. J1 wird abweichend vom Standard mitbestückt. Keine losen Einzelteile zusätzlich beilegen. |
| Ausschlüsse | Keine DNP-Bauteile. U2 bezeichnet die fünf Halblochkontakte der Leiterplatte und ist aus BOM, CPL und Schablone ausgeschlossen. |
| Export | Kupferflächen neu füllen, automatische Positions- und Winkelkorrektur aktivieren, DNP ausschließen. Keine globalen Plugin-Anpassungen. |

## Preisreferenz

JLCPCB kalkulierte am 30.12.2026 für 20 bestückte Module mit J1 und
aktivierten Halblochkontakten 108,00 € (5,40 € je Modul). Die Einzelplatine
wurde ohne eigenen Nutzen hochgeladen. Siehe auch den
[Kostenvergleich mit integriertem ORing Power](../../../Kit_Assembly_Decision.md).

## Auswahl für die Vorbestückung

| Referenz | IPN | Hersteller und MPN | LCSC Part # |
| --- | --- | --- | --- |
| C1, C5 | ENP-00006 | KEMET C1206C104K1RACTU | C141183 |
| C2 | ENP-00179 | Panasonic EEEFK0J470R | C336203 |
| C3 | ENP-00007 | Samsung Electro-Mechanics CL31B106KAHNNNE | C14860 |
| C4 | ENP-00008 | Kyocera AVX TAJB476K010RNJ | C22036 |
| D1, D2 | ENP-00055 | Vishay SS14-E3/61T | C47460 |
| J1 | ENP-00119 | JST B2B-PH-SM4-TBT | C265003 |
| U1 | ENP-00009 | Texas Instruments LM3940IMPX-3.3/NOPB | C544820 |

C2, C3 und U1 entsprechen den im Pilotauftrag gewählten Ersatzartikeln.
C2 ist 5,8 mm hoch. Das vorhandene 5,4-mm-Modell bildet die Höhe nur
näherungsweise ab. Die Mehrhöhe ist für dieses Modul unkritisch.

## Orientierung in der Vorschau

Blick auf die Vorderseite mit J1 links und dem einzelnen Halbloch oben.
Die CPL enthält die Korrekturen bereits. C2 und C4 beim Upload nicht
pauschal ein zweites Mal drehen. Die Markierungen mit den Pads vergleichen.

| Referenz | Seite | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| C1 | Top | – | 180° | Unpolarisiert, waagerecht |
| C2 | Top | 180° | 0° | Plus links an +3V3_SYS, Minusstreifen rechts |
| C3 | Top | – | 0° | Unpolarisiert, waagerecht |
| C4 | Top | 180° | 90° | Plusstreifen unten an +3V3_EXT, Minus oben |
| C5 | Top | – | 270° | Unpolarisiert, senkrecht |
| D1 | Top | – | 270° | Kathodenstreifen oben an +3V3_SYS |
| D2 | Top | – | 90° | Kathodenstreifen unten an +3V3_SYS |
| J1 | Top | – | 90° | Steckrichtung senkrecht zur Platine, Signalpins rechts am Gehäuse, Pin 1 (GND) unten, Pin 2 (+5 V) oben |
| U1 | Top | – | 180° | Pin 1 (+5 V) links oben, Kühlfahne (GND) rechts |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC, DRC und Schaltplanabgleich | Je 0 aktive Befunde nach Neufüllen der Zonen. Keine offenen Verbindungen. Der Kupferabstand zur Platinenkante ist in den Projektregeln deaktiviert. Randbohrungen bei der Fertigerprüfung ausdrücklich kontrollieren. |
| Gerber und Bohrdaten | ZIP geprüft, 13 Dateien. Geschlossene Kontur, vier 0,3-mm-Durchkontaktierungen und fünf 1,0-mm-Randbohrungen. Vergleichsexport aus temporärer Projektkopie bis auf Zeitstempel identisch. |
| BOM, CPL und Schablone | BOM und CPL bytegleich zum Vergleichsexport. Alle neun Referenzen genau einmal platziert, Artikel mit InvenTree abgeglichen. 22 Pastenöffnungen auf den erwarteten Pads oben, keine unten. |
| Matching und Platzierung | Pilot mit sieben Treffern nach manueller Artikelauswahl. Erneuten Upload aller drei aktuellen Dateien, Verfügbarkeit und Orientierung insbesondere von C2 und C4 noch bestätigen. |
| Fertigung, Passprobe und Funktion | Offen. Nach Fertigung Sitz auf dem Träger, Versorgungspfade und Reglerstabilität mit C4 gemäß [Projektübersicht](../README.md) prüfen. |

Vor der Freigabe den Prüfstatus gemäß [Fertigungsstandard](../../../Manufacturing_Convention.md) aktualisieren.
