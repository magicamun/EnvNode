# SX1262-Remote Rev. 0.1 auf Sense Uno S3 Rev. 0.1

Prüfanleitung für das FullSize-Hostmodul in Slot A, Stand df9e424.
Für jedes Exemplar ein eigenes Protokoll führen. Alle Schritte sind zunächst ungeprüft.

[Stückliste](../../hardware/kicad/Modules/FullSize/SX1262-Remote/BOM.csv) ·
[Einbau und Schaltplanprüfung](../../hardware/kicad/Modules/FullSize/SX1262-Remote/Integration.md) ·
[Antennenoptionen](../../hardware/kicad/Modules/FullSize/SX1262-Remote/README.md#antenna-options)

## 1. Bestückung und Einbau ohne Versorgung

Bereitlegen: Multimeter, strombegrenzte Versorgung für den Host, Oszilloskop mit kurzer Massefeder, bei Bedarf Logikanalysator mit 3,3-V-Eingängen. Für den Funkversuch passende Antenne und geprüfte Gegenstelle vorsehen.

- [ ] Alle Versorgungen einschließlich USB trennen. Pin 1 von U1 PCA9536D, U2 E22-900M22S und U3 24LC32 am Layout kontrollieren. Lötbrücken und offene Randkontakte an U2 unter Vergrößerung prüfen.
- [ ] Q1 BC817, R3 1 kΩ, R1/R2/R4 je 10 kΩ, C2 22 µF und C1/C3/C4 je 100 nF prüfen. U3 und Abblockung sind Pflicht. Bei unbestücktem JDBG1/JRF1 direkt an den Pads messen.
- [ ] Am losen Modul zwischen J1.2 und J1.1 auf Kurzschluss prüfen. Ladeverhalten der Kondensatoren abwarten. Durchgang von J1.2 zu U2.9 und von J1.1 zu U2.10 prüfen. J1.4 (+5 V) darf keine direkte Verbindung zu J1.2 haben.
- [ ] J1 sitzt unten. Pin 1 auf J5.1 ausrichten, beide M2,5-Stützen müssen spannungsfrei passen. Freiraum zu J2/J3 sowie Antennenkabel prüfen. Zum Host-Vortest Modul wieder abziehen.

## 2. Erstes Einschalten

1. Am bekannten, funktionierenden Host die Brücke J7 im spannungsfreien Zustand prüfen. Nur einen vorgesehenen Versorgungsweg verwenden. Ohne Modul an J5.2 gegen J5.1 rund 3,3 V prüfen und Ruhestrom als Vergleich erfassen. Bei falscher Spannung abbrechen.
2. Abschalten, USB abziehen, Entladung abwarten. Modul einsetzen und genau eine passende Antenne anschließen. Bei IPEX bleibt U2.21 frei. JRF1 führt ausschließlich Logiksignale.
3. Mit Strombegrenzung einschalten. Grenze anhand des geprüften Host-Anlaufstroms und der zulässigen Versorgung festlegen. Spannung an JDBG1.2 und direkt an U2.9 gegen lokale Masse vergleichen. Stromaufnahme und Temperatur beobachten.
4. Bei Strombegrenzung, auffälliger Erwärmung, Spannungseinbruch oder Neustarts sofort abschalten. Modul abziehen und Host allein nachprüfen. Keine Fremdspannung an JDBG1 einspeisen.

## 3. Messpunkte

Die kleinen Siebdrucktexte können schwer lesbar sein. Pin 1 am quadratischen Pad anhand des PCB-Layouts identifizieren. Bei JDBG1 liegen 1/2, 3/4 bis 9/10 jeweils gegenüber.

| Anschluss | Signal | Erwartung |
| --- | --- | --- |
| JDBG1.1 / .10 | GND | Messbezug |
| JDBG1.2 | +3V3_SYS | nominal 3,3 V |
| JDBG1.3 / .4 / .5 | SCK / MOSI / MISO | GPIO12 / 11 / 13 |
| JDBG1.6 | NSS | GPIO10, in Ruhe High |
| JDBG1.7 | DIO1 | GPIO5, konfigurierter Interrupt |
| JDBG1.8 | BUSY | GPIO8, vor neuem Befehl Low |
| JDBG1.9 | NRST | PCA9536 IO0, in Ruhe High |
| JRF1.1 / .2 / .3 | DIO2/TXEN / RXEN / GND | TX High/Low, RX Low/High |

## 4. Identifikation auf I²C0

Nur mit geeignetem Host-Diagnosezugriff fortfahren. Ohne diesen die folgenden Punkte als offen protokollieren. Kein Firmwarewechsel erforderlich für die Sicht- und Versorgungsprüfung.

- [ ] Externe Teilnehmer abziehen. J1.5 SDA (GPIO14) und J1.6 SCL (GPIO15) müssen in Ruhe High sein. I²C1 bleibt unbenutzt.
- [ ] Mit lesender Diagnose die 7-Bit-Adressen prüfen. Der Host allein liefert 0x50. Mit Modul kommen 0x41 (U1) und 0x52 (U3) hinzu. Fehlen beide, zuerst Masse, Versorgung und Steckversatz prüfen.
- [ ] Fehlt nur 0x52, U3.1 und U3.3 gegen GND sowie U3.2 gegen 3,3 V prüfen. Bei 0x53 die Verbindung J1.3 zu J5.3 und dessen Massekontakt kontrollieren.
- [ ] Moduldatensatz auslesen und sichern. Eine Antwort auf 0x52 bestätigt nur die Erreichbarkeit. Bei leerem oder falschem Datensatz die automatische Aktivierung sperren. Nur mit freigegebenem SX1262-Remote-Profil provisionieren und zurücklesen. Host-EEPROM 0x50 unverändert lassen.

## 5. Funktion mit freigegebener Funkdiagnose

Erst mit passendem Prüfprogramm und geklärter Modulidentität fortfahren. Das Verfahren setzt keine bereits implementierte automatische Treiberaktivierung voraus.

1. IO0 gezielt als Reset verwenden. An JDBG1.9 Low-Impuls und Rückkehr auf High beobachten. BUSY muss anschließend Low erreichen. Bei dauerhaftem High abbrechen und Versorgung, Reset und U2.14 prüfen.
2. Status des [SX1262](https://www.semtech.com/products/wireless-rf/lora-connect/sx1262) mit GetStatus lesen. NSS muss den SPI-Transfer einrahmen. Plausible, wiederholbare Antwort nachweisen. Bei konstant 0x00 oder 0xFF zunächst NSS, Takt, MOSI und MISO gemeinsam aufzeichnen.
3. DIO2 als RF-Schalter aktivieren und DIO1 für den jeweiligen Abschlussinterrupt konfigurieren. Zuerst ein bekanntes Paket empfangen. RXEN muss High sein. Nutzdaten und IRQ prüfen, Interrupt quittieren.
4. Mit abgestimmter Gegenstelle und zulässigem Funkprofil bei kleiner Leistung beginnen. TXEN und RXEN an JRF1 prüfen. Empfang des gesendeten Pakets an der Gegenstelle bestätigen. Anschließend erneuten Empfang am Prüfling nachweisen.
5. Unter höchster vorgesehener Sendelast mit gleichzeitig aktivem Host an U2.9 messen. Auf TXEN triggern. Je Versorgungsweg Minimum, Welligkeit, Spitzenstrom und Neustarts dokumentieren. Mit den Betriebsgrenzen der tatsächlich bestückten Bauteile vergleichen. Bei Grenzverletzung, Reset oder Paketfehlern keine Freigabe erteilen.

## 6. Prüfprotokoll

Exemplar / Los ______ · Host-ID ______ · Datum / Prüfer ______ · Diagnoseversion ______
Antenne / Gegenstelle ______ · Profil / Sendeleistung ______ · JDBG1/JRF1 bestückt ______

| Prüfschritt | Messwert oder Beobachtung | OK / Fehler / offen |
| --- | --- | --- |
| Sichtprüfung, Durchgang, Passung | | |
| Host allein / mit Modul, Strom und Spannung | | |
| 0x50 / 0x41 / 0x52, Datensatz und Revision | | |
| Reset, BUSY, SPI-Status, DIO1 | | |
| RX → TX → RX, Pakete korrekt / gesamt | | |
| Versorgungspfad 1, Umin / Uss / Imax / Resets | | |
| Versorgungspfad 2, Umin / Uss / Imax / Resets | | |

Offene Punkte und Messdateien ______ · Entscheidung ______ · Unterschrift ______

Bei fehlender Funkdiagnose nur den geprüften Teil bestätigen. Eine vollständige Funktionsfreigabe erfordert bestandene Identifikation, bidirektionalen Funkversuch und Lastmessung für alle vorgesehenen Versorgungswege.
