# SX1262-Remote Rev. 0.3 mit E22-Carrier Rev. 0.2

Grundplatine ENK-00068 mit Carrier ENK-00067. Erstinbetriebnahme am Sense Uno S3 Rev. 0.1, Slot A. Pro Platinenpaar ein Protokoll ausfüllen. Die Prüfschritte beschreiben Sollwerte. Messungen am Prototyp stehen aus.

[Grundplatine](../../hardware/kicad/Modules/FullSize/SX1262-Remote/Integration.md) · [Stückliste Grundplatine](../../hardware/kicad/Modules/FullSize/SX1262-Remote/BOM.csv) · [Carrier](../../hardware/kicad/Adapter/EBYTE%20E22-Carrier/Integration.md) · [Stückliste Carrier](../../hardware/kicad/Adapter/EBYTE%20E22-Carrier/BOM.csv)

## 1. Beide Platinen getrennt und spannungslos prüfen

Bereitlegen: Multimeter, strombegrenzte Versorgung für den Host, Oszilloskop mit kurzer Massefeder, bei Bedarf Logikanalysator mit 3,3-V-Eingängen. Für den Funkversuch passende Antenne und geprüfte Gegenstelle vorsehen.

USB und alle weiteren Versorgungen vor jedem Umstecken trennen. Entladung der Kondensatoren abwarten. Bei Kurzschluss, falscher Orientierung oder unklarer Kontaktbelegung abbrechen.

| Bauteil | Grundplatine Rev. 0.3 | Carrier Rev. 0.2 |
| --- | --- | --- |
| C1 | entfällt | 100 nF erforderlich |
| C2 | 22 µF optional, standardmäßig frei | 22 µF erforderlich |
| C3, C4 | je 100 nF erforderlich | entfallen |
| J1 | 2×7 unten zum Host J5 | zwei 1×11 Stiftleisten unten zur Grundplatine |
| J2 | zwei 1×11 Buchsenleisten oben | entfällt |
| U2 | sitzt auf dem Carrier | EBYTE E22-900M22S |

### Grundplatine

- [ ] Pin 1 von U1 PCA9536D und U3 24LC32 prüfen. Q1 BC817, R3 1 kΩ und R1/R2/R4 je 10 kΩ kontrollieren. Für unbestückte JDBG1/JRF1 die Pads als Messpunkte nutzen.
- [ ] J1.2 → J2.9 und J1.1 → J2.10 auf Durchgang prüfen. Zwischen J1.1 und J1.2 darf kein dauerhafter Kurzschluss bestehen. J1.4 (+5 V) darf keine direkte Verbindung zu J1.2 haben.
- [ ] Position 21 an J2 mit einem isolierenden Stopfen verschließen. Die Markierung „21 KEY“ liegt rechts neben dem Kontakt.

### Carrier

- [ ] E22-Ausrichtung und alle Randkontakte unter Vergrößerung prüfen. Vor dem Einlöten den Stift J1.21 entfernen. Von der Bauteilseite bei Pin 1 oben links liegt 21 rechts an zweiter Stelle von oben. Von unten ist die Ansicht gespiegelt.
- [ ] J1.9 → U2.9 → C1.1 und C2.1 auf Durchgang prüfen. C1.2 und C2.2 müssen an GND liegen. Zwischen J1.9 und J1.10 darf kein dauerhafter Kurzschluss bestehen. Das leere Pad J1.21 muss von U2.21 (ANT) isoliert sein.

## 2. Stufenweise einschalten

1. Am geprüften Host J7 kontrollieren. Nur einen Versorgungsweg verwenden. Ohne Grundplatine J5.2 gegen J5.1 messen, rund 3,3 V erwarten und den Strom als Vergleich notieren.
2. Abschalten. J1 der Grundplatine mit J5 des Hosts verbinden, Pin 1 auf Pin 1. Beide M2,5-Stützen spannungsfrei verschrauben, bevor der Carrier die untere Schraube verdeckt.
3. Ohne Carrier und ohne aktive Funkdiagnose strombegrenzt einschalten. J2.9 gegen J2.10 sowie JDBG1.2 gegen JDBG1.1 prüfen. Beide müssen rund 3,3 V führen. Die Identifikation in Abschnitt 4 ist bereits jetzt möglich. Bei falscher Spannung den Carrier nicht einsetzen.
4. Abschalten und entladen. Carrier mit Pin 1 auf Pin 1 einsetzen. Beide Reihen müssen ohne Versatz sitzen. Freiraum zwischen Schraubenkopf und Lötstellen kontrollieren. Die Kodierung verhindert keinen schrägen Kontakt. Passende Antenne an IPEX anschließen. JRF1 führt nur Logiksignale.
5. Mit Strombegrenzung einschalten und Stromaufnahme vergleichen. Spannung am Carrier an C1.1 gegen C1.2 messen und mit JDBG1.2 vergleichen. Bei auffälliger Erwärmung, Strombegrenzung, Einbruch oder Neustarts abschalten und die zuletzt eingesetzte Platine getrennt prüfen.

Ab hier bezeichnen J1, J2, U1 und U3 die Grundplatine und U2 das Funkmodul auf dem Carrier.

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
5. Unter höchster vorgesehener Sendelast mit gleichzeitig aktivem Host am Carrier direkt an C1.1 gegen C1.2 messen. Auf TXEN triggern. Je Versorgungsweg Minimum, Welligkeit, Spitzenstrom und Neustarts dokumentieren. Mit den Betriebsgrenzen der tatsächlich bestückten Bauteile vergleichen. Bei Grenzverletzung, Reset oder Paketfehlern keine Freigabe erteilen.

## 6. Prüfprotokoll

Grundplatine / Los ______ · Carrier / Los ______ · Host-ID ______ · Datum / Prüfer ______ · Diagnoseversion ______
C2 Grundplatine bestückt ja / nein ______ · Antenne / Gegenstelle ______ · Profil / Sendeleistung ______ · JDBG1/JRF1 bestückt ______

| Prüfschritt | Messwert oder Beobachtung | OK / Fehler / offen |
| --- | --- | --- |
| Sichtprüfung, Durchgang, Passung | | |
| Host allein, Strom und Spannung | | |
| Grundplatine ohne Carrier, J2.9 und Strom | | |
| Mit Carrier, C1.1 am Carrier und Strom | | |
| 0x50 / 0x41 / 0x52, Datensatz und Revision | | |
| Reset, BUSY, SPI-Status, DIO1 | | |
| RX → TX → RX, Pakete korrekt / gesamt | | |
| Versorgungspfad 1, Umin / Uss / Imax / Resets | | |
| Versorgungspfad 2, Umin / Uss / Imax / Resets | | |

Offene Punkte und Messdateien ______ · Entscheidung ______ · Unterschrift ______

Bei fehlender Funkdiagnose nur den geprüften Teil bestätigen. Eine vollständige Funktionsfreigabe erfordert bestandene Identifikation, bidirektionalen Funkversuch und Lastmessung für alle vorgesehenen Versorgungswege.
