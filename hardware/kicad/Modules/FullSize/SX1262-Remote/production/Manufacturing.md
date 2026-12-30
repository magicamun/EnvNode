# SX1262-Remote – Fertigungsstand 0.3.1

**30.12.2026 · Lokal und in der JLCPCB-Vorschau geprüft. Fertigungsfreigabe offen.**

U3 und C4 liegen auf der Vorderseite. Das EEPROM-Routing folgt der
[FullSize-Vorlage](../../Empty-THT/README.md). Der [E22-Carrier 0.2](../../../../Adapter/EBYTE%20E22-Carrier/README.md)
bleibt eine eigene Baugruppe. Die [Kit-BOM](../BOM.csv) enthält auch die Teile zur Kundenmontage.

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENK-00068 enthält ENP-00217 für Rev. 0.3. Zuordnung für 0.3.1 vor Freigabe mit InvenTree abgleichen. |
| Upload | [SX1262-Remote_0.3.1.zip](SX1262-Remote_0.3.1.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 38 × 64 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Schwarz gemäß [Farbkonvention](../../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte und Nutzen | Castellated Holes = No. Einzelplatine hochladen. Nutzenbildung, Fertigungsränder und Lieferform im Angebot prüfen. |
| Bestückung | Nur Vorderseite (Top), neun Positionen, sechs Artikel |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Auswahl für die Vorbestückung

| Referenz | Anzahl | IPN | Hersteller und MPN | LCSC Part # |
| --- | ---: | --- | --- | --- |
| C3, C4 | 2 | ENP-00006 | KEMET C1206C104K1RACTU | C141183 |
| Q1 | 1 | ENP-00035 | Semtech Electronics Ltd. BC817-25(6CS) | C118725 |
| R1, R2, R4 | 3 | ENP-00018 | Yageo RT1206BRD0710KL | C136889 |
| R3 | 1 | ENP-00036 | Vishay CRCW12061K00FKEA | C844942 |
| U1 | 1 | ENP-00162 | NXP Semiconductors PCA9536D,118 | [C2688883](https://www.lcsc.com/product-detail/C2688883.html) |
| U3 | 1 | ENP-00102 | Microchip Technology 24LC32AT-I/SN | C615715 |

Die 13 Positionen von ENK-00068 wurden mit InvenTree abgeglichen. R3 folgt
der konsolidierten IPN ENP-00036. Bei R1, R2 und R4 bleibt die Toleranz
der Kit-BOM von ±0,1 % erhalten. C3 und C4 können als KEMET C1206C104K1RAC7800 erscheinen.

Wegen Fehlbestand beim TI PCA9536DR (C529275) wurde U1 bei JLCPCB durch
NXP PCA9536D,118 ersetzt. Beide Herstellerartikel gehören zu ENP-00162.
C2688883 ist in InvenTree mit dem NXP-Artikel verknüpft. Der KiCad-Value
bleibt PCA9536D. Laut [NXP-Datenblatt](https://www.nxp.com/docs/en/data-sheet/PCA9536.pdf)
liegt IO0 für NRST an Pin 1. Die 7-Bit-I²C-Adresse bleibt 0x41.

## Preisreferenz vom 30.12.2026

JLCPCB-Angebot für die einseitig SMD-bestückte Modulplatine mit NXP-U1.
E22-Carrier und Teile zur Kundenmontage sind separat zu kalkulieren.
Versand und Steuern wurden nicht gesondert erfasst.

| Losgröße | Gesamtpreis | Pro Platine |
| ---: | ---: | ---: |
| 5 | 40,00 € | 8,00 € |
| 20 | 66,00 € | 3,30 € |
| 100 (Testangebot) | 308,00 € | 3,08 € |

Beim Preisvergleich für 100 Stück hat JLCPCB die Einzelplatinen selbst zu einem Nutzen zusammengefasst. Die Exportdateien beschreiben weiterhin die Einzelplatine. Die Lieferform ist vor einer Bestellung zu klären.

## Kundenmontage und Ausschlüsse

| Referenz | Montage |
| --- | --- |
| J1 | ENP-00059, 2×7-Stiftleiste auf der Rückseite |
| J2 | Zwei 1×11-Buchsenleisten ENP-00218 auf der Vorderseite. Position 21 gemäß Aufdruck sperren. Herstellerartikel in InvenTree noch offen. |
| JDBG1, JRF1 | Optional. Fünf Kontaktpaare ENP-00146 und drei Einzelpositionen ENP-00145. Die Bohrungen dürfen frei bleiben. |
| C2 | Optionaler 22-µF-Puffer ENP-00163 (C12891). Lose beilegen, standardmäßig unbestückt. Beide Pads ohne Paste. |
| E22-Carrier | ENK-00067 separat auf J2 stecken. Pin 1 beachten. U2, C1 und C2 des Carriers gehören ausschließlich zur Carrier-BOM. Beide Carrier-Kondensatoren sind erforderlich. |

J1, J2, JDBG1, JRF1 und C2 sind für die Fremdbestückung DNP. H1/H2 sind Montagebohrungen.

## Orientierung in der Vorschau

Blick von vorne mit dem Modulanschluss J1 oben und J2 unten.

| Referenz | Seite | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| U1 | Top | – | 0° | Pin 1 (NRST) links unten, Anschlussreihen oben und unten |
| U3 | Top | – | 270° | Pin 1 (A0) links oben, C4 oberhalb des EEPROMs |
| Q1 | Top | – | 0° | Pin 1 (Basis) rechts unten, einzelner Kollektor links |
| R1, R4 | Top | – | 90° | Senkrecht, unpolarisiert |
| C3, R2, R3 | Top | – | 0° | Waagerecht, unpolarisiert |
| C4 | Top | – | 180° | Waagerecht, unpolarisiert |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC | Keine Fehler. Drei Warnungen zu den ungenutzten Anschlüssen +5V, I2C1_SDA und I2C1_SCL. |
| DRC und Schaltplanabgleich | Nach Neufüllen der Zonen keine Fehler, offenen Verbindungen oder Schaltplanabweichungen. Eine Bibliothekswarnung an C2 wegen der lokal entfernten Pastenöffnungen. Nach Bibliotheksupdates erneut prüfen. |
| Gerber und Bohrdaten | 13 Dateien, 68 metallisierte und zwei nicht metallisierte Bohrungen. |
| BOM, CPL und Schablone | Neun Referenzen je einmal. Mittelpunkte und LCSC-Nummern mit dem PCB abgeglichen. 31 Pastenöffnungen vorne, keine hinten und keine an C2. |
| JLCPCB | Matching der sechs Artikel einschließlich C2688883 bestätigt. Alle neun Positionen sitzen in der Vorschau korrekt auf der Vorderseite. |
| Passprobe und Funktion | Offen. J2-Kodierung, Steckhöhe und Abstand zum Carrier prüfen. EEPROM, NRST und Funkbetrieb gemäß [Integrationshinweisen](../Integration.md) testen. |
