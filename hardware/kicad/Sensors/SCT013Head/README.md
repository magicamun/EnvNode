# SCT013Head Rev. 0.2.1

ENK-00057 und ENP-00202 beziehen sich auf den bisherigen Stand 0.2. Die ältere REVIEW.md behandelt Rev. 0.1.

## Anschlussänderung 0.2.1

ADC1 erhält den vierpoligen JST-PH-Stecker B4B-PH-K-S auf der Vorderseite.
Pin 1 ist GND, Pin 2 bleibt offen (NC), Pin 3 führt ADC und Pin 4 liefert
die 3,3-V-Versorgung vom Mainboard. Keine 5-V-Verbindung auf dem Head.
Den Stecker von Hand montieren und ein passendes Steckkabel verwenden.
Vor dem Aufbau die Freigängigkeit neben der Klinkenbuchse und im Gehäuse prüfen.

Der Patchstand ist eine projektspezifische Ausnahme für den Rasterwechsel
von 2,54 auf 2,00 mm. Die Bohrbilder sind nicht austauschbar. Die bisherige
Pigtail-Anleitung gilt nur für 0.2. Alte Fertigungsdaten liegen unter
`production/archive/0.2`. Die InvenTree-Kit-BOM bleibt auf Stand 0.2.

## J1 und Erprobungsstand

Rev. 0.1 führte das Sensorsignal von J1.3 zu R1.1. Der Umbau durch
Auftrennen der Leiterbahn und eine Drahtbrücke wurde an Rev. 0.1
erfolgreich erprobt. Rev. 0.2 setzt die beabsichtigte Änderung im Layout
um. J1.2 führt zu R1.1, J1.3 ist offen und J1.1 bleibt an VBIAS.

Eine Platine der Rev. 0.2 wurde gefertigt. Bestückung und Funktionstest
dieser Platine stehen noch aus. Beim Erstaufbau die Kontaktbelegung mit
einem unbelasteten Prüfstecker nach der [Aufbauanleitung](../../../../docs/site/sensors/sct013-head/assembly.md)
kontrollieren. Die ältere [Footprint-Notiz](Lumberg_1503_09_Footprint.md)
bezeichnet Spitze und Ring abweichend.

## Bestückung

Beim Selbstlötkit montiert der Kunde alle Teile. Für die vorbestückte
Variante im Fertigungsexport DNP ausschließen und nur die Rückseite wählen.
Die sechs vorbestückten Teile entfallen als lose Beilage.

| Position | IPN | Menge | Montage |
| --- | --- | ---: | --- |
| R1–R4 | ENP-00018 | 4 | Rückseite, 10 kΩ ±0,1 %, Yageo RT1206BRD0710KL |
| C1 | ENP-00044 | 1 | Rückseite, 10 nF |
| C2 | ENP-00007 | 1 | Rückseite, 10 µF, Samsung Electro-Mechanics CL31B106KAHNNNE |
| J1 | ENP-00125 | 1 | Kunde montiert Lumberg 1503 09 von oben |
| ADC1 | ENP-00025 | 1 | Kunde montiert JST B4B-PH-K-S von oben. |

Sollwerte für den Export sind drei BOM-Zeilen, sechs Positionen auf der
Rückseite und zwölf Pastenöffnungen.
