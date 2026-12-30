# DuoRelay – Fertigungsstand 0.3.1

**30.12.2026 · Neuer Routingstand lokal geprüft. JLCPCB-Vorschau für das aktualisierte ZIP und Fertigungsfreigabe offen.**

U2 und C1 liegen ab 0.3.1 auf der Vorderseite. Die FullSize-Schnittstelle
bleibt auf 0.3. Die Abbildungen der bisherigen [Anleitung](../README.md)
zeigen U2 und C1 noch auf der Rückseite.

## Aktualisiertes EEPROM-Routing

Die Leiterbahnen und Vias für U2 und C1 entsprechen der [FullSize-Vorlage Empty-THT 0.3.1](../../Empty-THT/README.md). Die neue Führung lässt mehr Platz für Anschlüsse an J1. Ein zusätzliches GND-Via bei X 146,84 mm und Y 39,90 mm verbindet die Masseflächen auf dem DuoRelay.

Gegenüber dem ersten Export von 0.3.1 haben sich beide Kupferlagen, die metallisierten Bohrungen und deren Bohrplan geändert. Für die Bestellung das neue ZIP verwenden. BOM und CPL sind bytegleich zum zuvor geprüften Stand.

## Bestellung bei JLCPCB

| Merkmal | Festlegung |
| --- | --- |
| PCB und Kit | ENK-00002 enthält ENP-00104 mit Stand 0.3. Vor Freigabe den PCB-Stand 0.3.1 in InvenTree abgleichen. |
| Upload | [Duo_Relay_Module_0.3.1.zip](Duo_Relay_Module_0.3.1.zip), [bom.csv](bom.csv) und [positions.csv](positions.csv) zusammen verwenden |
| Werkzeuge | KiCad 10.0.5, JLCPCB Fabrication Toolkit 5.3.0 |
| Leiterplatte | 38 × 64 mm, FR4, 1,6 mm, zwei Kupferlagen mit je 35 µm |
| Lötstoppmaske und Oberfläche | Schwarz gemäß [Farbkonvention](../../../../PCB_Color_Convention.md). Oberflächenfinish bei Bestellung festlegen. |
| Halblochkontakte und Nutzen | Castellated Holes = No. Einzelplatine hochladen. Nutzenbildung, Fertigungsränder und Lieferform im Angebot prüfen. |
| Bestückung | Nur Vorderseite (Top), 14 Positionen, 8 Artikel |
| Export | Kupferflächen neu füllen, DNP ausschließen, automatische Positions- und Winkelkorrektur aktivieren. Keine manuellen FT Rotation Offsets. |

## Preisreferenz vom 30.12.2026

JLCPCB-Angebot vor der Routingänderung für die einseitig SMD-bestückte Platine. Relais, Klemmen, Stiftleiste und Befestigungssatz sind separat zu kalkulieren. Versand und Steuern wurden nicht gesondert erfasst.

| Losgröße | Gesamtpreis | Pro Platine (gerundet) |
| ---: | ---: | ---: |
| 5 | 39,39 € | 7,88 € |
| 20 | 54,07 € | 2,70 € |

## Auswahl für die Vorbestückung

| Referenz | Anzahl | IPN | Hersteller und MPN | LCSC Part # |
| --- | ---: | --- | --- | --- |
| C1 | 1 | ENP-00006 | KEMET C1206C104K1RACTU | C141183 |
| D1, D2 | 2 | ENP-00033 | Semtech Electronics Ltd. 1N4148W | C81598 |
| D3, D4 | 2 | ENP-00064 | Yongyu Photoelectric SZYY1206R | C434438 |
| Q1, Q2 | 2 | ENP-00035 | Semtech Electronics Ltd. BC817-25(6CS) | C118725 |
| R1, R2 | 2 | ENP-00036 | Vishay CRCW12061K00FKEA | C844942 |
| R3, R4 | 2 | ENP-00016 | Yageo RT1206BRD07100KL | C728669 |
| R5, R6 | 2 | ENP-00065 | Yageo RC1206FR-071K5L | C114929 |
| U2 | 1 | ENP-00102 | Microchip Technology 24LC32AT-I/SN | C615715 |

Für R5/R6 bleibt Vishay CRCW12061K50FKEA als Alternative für die Handbestückung erhalten. Beide Varianten haben 1,5 kΩ ±1 %, 250 mW und Bauform 1206.

Wegen Fehlbestand bei Kingbright C598298 und Diotec C3200236 wurden D3/D4 und Q1/Q2 im Bestückungsdialog ersetzt. Die bisherigen Artikel bleiben in InvenTree erhalten.

Für Q1/Q2 bestätigt das [Semtech-Datenblatt, Seite 1](https://www.lcsc.com/datasheet/C118725.pdf) die Pinbelegung. Pad 1 ist die Basis, Pad 2 der Emitter an GND und Pad 3 der Kollektor am jeweiligen Relaisspulenanschluss. Die CPL benötigt keinen zusätzlichen Winkelversatz.

## Kundenmontage und Ausschlüsse

| Referenz | Montage |
| --- | --- |
| J1 | ENP-00059, ECON Connect SL14G2, 2×7-polige Stiftleiste auf der Rückseite |
| J3, J4 | ENP-00034, Metz Connect 31101103, Schraubklemmen vorne. Passprobe mit dem verwendeten Phoenix-Footprint durchführen. |
| K1, K2 | ENP-00023, Finder 34.51.7.005.0010, Relais vorne |
| H1, H2 | Montagebohrungen ohne Bestückung. Befestigungssatz gemäß [Kit-Beschreibung](../README.md#mechanical-geometry). |

J1, J3, J4, K1 und K2 sind für die Fremdbestückung DNP. Beim Selbstlötkit montiert der Kunde auch die 14 SMD-Teile.

## Orientierung in der Vorschau

Blick von oben mit J1 oben und den Klemmen unten. Pin 1 der Dioden und LEDs ist die Kathode.

| Referenz | Seite | FT Rotation Offset | CPL-Winkel | Sollposition |
| --- | --- | --- | ---: | --- |
| U2 | Top | – | 270° | Pin 1 links oben, C1 oberhalb des EEPROMs |
| D1, D2 | Top | – | 90° | Beide Kathodenstreifen unten |
| D3 / D4 | Top | – | 0° / 180° | Kathoden jeweils zur Außenkante, D3 links und D4 rechts |
| Q1 | Top | – | 0° | Pin 1 rechts unten, einzelner Kollektor links |
| Q2 | Top | – | 180° | Pin 1 links oben, einzelner Kollektor rechts |
| R1, R2 / R3, R4 | Top | – | 270° / 90° | Senkrecht, unpolarisiert |
| C1, R5 / R6 | Top | – | 180° / 0° | Waagerecht, unpolarisiert |

## Prüfstatus

| Prüfung | Ergebnis am 30.12.2026 |
| --- | --- |
| ERC | Keine Fehler. Neun bereits vorhandene Warnungen. Sechs ungenutzte I²C1- und SPI-Signale am Modulstecker sowie gleichnamige lokale und globale Labels für +3V3_SYS, I2C0_SDA und I2C0_SCL. |
| DRC und Schaltplanabgleich | Nach Neufüllen der Zonen keine Fehler, Warnungen, offenen Verbindungen oder Schaltplanabweichungen. J1 und U2 teilen die vorgesehenen I²C0- und Versorgungssignale. |
| Kontaktbereich | Zusätzliche temporäre DRC-Regel für 8 mm Abstand zwischen Netzklasse 250VAC und übrigen Netzen bestanden. Die Prüfung deckt keine Freigabe für Netzspannung ab. Siehe [Einsatzgrenzen](../README.md#relay-contact-region). |
| Gerber, Bohrdaten und Schablone | Kontur und Bohrdaten im ZIP enthalten. 36 Pastenöffnungen auf den 14 SMD-Positionen vorne, keine hinten. |
| BOM und CPL | Alle 14 Referenzen je einmal. Mittelpunkte und LCSC-Nummern mit dem PCB abgeglichen. Keine THT-Positionen oder Montagebohrungen enthalten. |
| JLCPCB | Beim ersten Export waren alle acht Artikel und 14 Platzierungen bestätigt. Nach dem Upload des neuen ZIP die Vorschau und Verfügbarkeit erneut prüfen. |
| Passprobe und Funktion | Offen. Mechanik, Modulstecker und Befestigung prüfen. EEPROM an den vorgesehenen Slot-Adressen sowie beide Relaiskanäle und die Helligkeit der neuen LEDs mit den 1,5-kΩ-Vorwiderständen testen. |
