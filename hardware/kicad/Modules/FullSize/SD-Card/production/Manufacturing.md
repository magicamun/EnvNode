# SD-Card – Fertigungsstand 0.1.1

**30.12.2026 · Lokal und in der JLCPCB-Vorschau geprüft. Fertigungsfreigabe offen.**

U2 und C1 liegen zusammen mit R1 auf der Vorderseite. Die Leitungen für
das EEPROM folgen der [FullSize-Vorlage](../../Empty-THT/README.md).
Die 5-V-Zuleitung für U1 verläuft auf der Rückseite. Steckerbelegung und
Befestigungsgeometrie bleiben gegenüber 0.1 unverändert.

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | Das Selbstlötkit ENK-00022 enthält ENP-00137 für Rev. 0.1. Vor Freigabe den PCB-Artikel für 0.1.1 in InvenTree klären. |
| Upload | [SD-Card_0.1.1.zip](SD-Card_0.1.1.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 38 × 64 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Schwarz gemäß [Farbkonvention](../../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte und Nutzen | Castellated Holes = No. Einzelplatine hochladen. Nutzenbildung, Fertigungsränder und Lieferform im Angebot prüfen. |
| Bestückung | Nur Vorderseite (Top), drei Positionen, drei Artikel |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Auswahl für die Vorbestückung

| Referenz | Anzahl | IPN | Hersteller und MPN | LCSC Part # |
| --- | ---: | --- | --- | --- |
| C1 | 1 | ENP-00006 | KEMET C1206C104K1RACTU | [C141183](https://www.lcsc.com/product-detail/C141183.html) |
| R1 | 1 | ENP-00018 | Yageo RT1206BRD0710KL | [C136889](https://www.lcsc.com/product-detail/C136889.html) |
| U2 | 1 | ENP-00102 | Microchip Technology 24LC32AT-I/SN | [C615715](https://www.lcsc.com/product-detail/C615715.html) |

- C1 kann als C1206C104K1RAC7800 erscheinen. [KEMET](https://search.kemet.com/component-documentation/download/specsheet/C1206C104K1RACTU) führt diese Nummer als Alias für denselben 100-nF-Kondensator (X7R, 100 V, 1206).
- R1 ist der Pull-up für Card Detect. Die Auswahl von 10 kΩ ±0,1 % folgt der bestehenden Kit-BOM. Panasonic ERA8AEB103V (C409062) ist als weitere Variante derselben IPN erfasst.
- U2 trägt den KiCad-Value 24LC32A-I/SN. Die MPN für die Gurtvariante lautet 24LC32AT-I/SN.

## Kundenmontage und Abgleich mit InvenTree

Alle neun Zeilen von ENK-00022 wurden am 30.12.2026 abgeglichen. Die drei
vorbestückten Teile entfallen als lose Beilage. J1 und U1 sind für die
Fremdbestückung DNP. H1 und H2 sind aus BOM und CPL ausgeschlossen.

| Position | Menge | Zuordnung und Montage |
| --- | ---: | --- |
| J1 | 1 | ENP-00059, ECON Connect SL14G2, 2×7-polige Stiftleiste auf der Rückseite |
| U1 | 1 | ENP-00136, Adafruit 254, vorne über die mitgelieferte 1×8-Stiftleiste montieren. ENP-00019 nur als Ersatz. |
| Modulbefestigung | je 1 | ENP-00164 Abstandshalter, ENP-00165 Schraube und ENP-00166 Mutter für die Montage am Mainboard |

Für U1 bestätigt [DigiKey 1528-1462-ND](https://www.digikey.com/en/products/detail/adafruit-industries-llc/254/5761230)
die in KiCad eingetragene Adafruit-Nummer 254. Der Lieferantenartikel ist
in InvenTree vorhanden, der Herstellerartikel und dessen Verknüpfung fehlen.
Die microSD-Karte gehört nicht zum Kit. Die M2-Befestigung für U1 ist noch
festzulegen. H1 vor U1 montieren und den Abstand unter dem Breakout prüfen.

## Orientierung in der Vorschau

Blick von vorne mit dem Modulanschluss J1 oben.

| Referenz | Seite | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| U2 | Top | – | 270° | Rechts oben, Pin 1 (A0) links oben am Gehäuse |
| C1 | Top | – | 180° | Waagerecht oberhalb von U2, unpolarisiert |
| R1 | Top | – | 270° | Senkrecht links von J1, unpolarisiert |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC | Keine Fehler. Sechs bekannte Warnungen zu den ungenutzten Signalen I2C1_SDA, I2C1_SCL und AUX_GPIO2 sowie gleichnamigen lokalen und globalen Labels für +3V3_SYS, I2C0_SDA und I2C0_SCL. |
| DRC und Schaltplanabgleich | Nach Neufüllen der Zonen keine Fehler, Warnungen, offenen Verbindungen oder Schaltplanabweichungen. |
| Gerber und Bohrdaten | 13 Dateien. 27 metallisierte Bohrungen einschließlich fünf Vias. Vier nicht metallisierte Bohrungen für U1 und zwei für H1/H2. |
| BOM, CPL und Schablone | C1, R1 und U2 je einmal. Mittelpunkte mit dem Layout abgeglichen. Zwölf Pastenöffnungen vorne, keine hinten. |
| Matching und Platzierung | Matching aller drei Artikel bestätigt. C1, R1 und U2 sitzen in der JLCPCB-Vorschau korrekt auf der Vorderseite. Pin 1 von U2 liegt links oben. |
| Passprobe und Funktion | Offen. Mechanik, EEPROM-Erkennung, Card Detect sowie SPI-Lese- und Schreibtest gemäß [Projekthinweisen](../README.md) prüfen. |
