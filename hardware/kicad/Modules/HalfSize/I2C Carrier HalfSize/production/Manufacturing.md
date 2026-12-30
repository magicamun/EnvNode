# I2C Carrier HalfSize – Fertigungsstand 0.1.1

Stand 30.12.2026 · Matching und Platzierung bei JLCPCB bestätigt. U2 und C1 liegen ab dieser Revision auf der Vorderseite.

## Bestellung bei JLCPCB

- Einzelplatine 38 × 32 mm, FR4, zwei Kupferlagen, 35 µm, 1,6 mm, schwarzer Lötstopplack, keine Castellated Holes. Oberfläche bei Bestellung wählen.
- [Gerber und Bohrdaten](I2C_Carrier_HalfSize_0.1.1.zip), [BOM](bom.csv) und [Positionen](positions.csv) gemeinsam verwenden. Kein eigener Nutzen.
- Für die EEPROM-Variante nur Top bestücken. Ohne EEPROM genügt die unbestückte Leiterplatte.

## Auswahl für die Vorbestückung

| Ref. | IPN | Hersteller und MPN | LCSC |
|---|---|---|---|
| C1 | ENP-00006 | KEMET C1206C104K1RACTU, 100 nF, 1206 | C141183 (C1206C104K1RAC7800) |
| U2 | ENP-00102 | Microchip Technology 24LC32AT-I/SN, SOIC-8 | C615715 |

## Kundenmontage und Abgleich mit InvenTree

- J1 auf der Rückseite, ENP-00059, ECON Connect SL14G2. J2 und J3 auf der Vorderseite, je ENP-00003, BKL 10120946. Alle drei THT-Verbinder sind für die Vorbestückung als DNP markiert.
- JP1/JP2 wählen SCL/SDA für J2, JP3/JP4 für J3. Ab Werk offen lassen. Je Paar beide Signale demselben Bus zuordnen. Pads 1–2 für I2C0 oder 2–3 für I2C1 verbinden. Niemals beide Brücken eines Jumpers schließen.
- U2 bleibt an I2C0. Slot A verwendet 0x52, Slot B 0x53. H1 ist eine Montagebohrung.
- Einzelteile im Artikelstamm zugeordnet. PCB und Kit in InvenTree nicht eindeutig identifiziert, daher kein Abgleich mit einer Kit-BOM.

## Orientierung in der Vorschau

Bei Draufsicht mit J1 oben liegt C1 (180°) oberhalb von U2 (270°). Pin 1 von U2 muss links oben liegen. Winkel gemäß Positionsdatei, keine manuellen Rotationskorrekturen.

## Prüfstatus

- KiCad 10.0.5 und Fabrication Toolkit 5.3.0. DRC mit neu gefüllten Zonen und Schaltplanabgleich ohne Verstöße, offene Verbindungen oder Footprint-Fehler.
- ERC ohne Fehler. Sieben Warnungen zu Labels mit nur einem Pin und drei zu gleichnamigen lokalen und globalen Labels.
- BOM und Positionsdatei enthalten übereinstimmend zwei Artikel und zwei Platzierungen. Zehn Pastenöffnungen oben, keine unten. 38 metallisierte Bohrungen und eine nicht metallisierte Bohrung.
- Matching und Platzierung von C1 und U2 in der JLCPCB-Vorschau bestätigt.
- Mechanische Passprobe und Funktionstest stehen noch aus.

## Preisreferenz

JLCPCB-Angebot vom 30.12.2026 für die einseitig bestückte EEPROM-Variante mit C1 und U2.

| Losgröße | Gesamtpreis | Stückpreis |
|---:|---:|---:|
| 5 | 22,50 € | 4,50 € |
