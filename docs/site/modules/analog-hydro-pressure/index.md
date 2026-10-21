# AnalogHydroPressure

AnalogHydroPressure ist ein FullSize-Modul für eine Zweileiter-Drucksonde mit
**4–20-mA-Ausgang**. Es erzeugt lokal die Sondenversorgung und digitalisiert den
Schleifenstrom. Diese Seite beschreibt **Revision 0.5**.

[Bestückungs- und Bring-up-Anleitung (PDF)](../../assets/downloads/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.5.pdf){ .md-button }

## Messpfad und Versorgung

Ein LT8330 erzeugt aus den 5 V des Modulslots die lokale Versorgung von etwa 24 V.
Der Schleifenstrom erzeugt am 150-Ω-Shunt (0,1 %) eine Spannung, die gefiltert,
begrenzt und am ADS1115-Eingang AIN0 gemessen wird.

| Schleifenstrom | Nominale Shuntspannung |
| --- | --- |
| 4 mA | 0,600 V |
| 12 mA | 1,800 V |
| 20 mA | 3,000 V |

Diese Werte prüfen den elektrischen Messpfad. Der zugehörige Druckbereich hängt
von der Sonde ab; Nullpunkt und Endwert müssen mit der konkreten Sonde kalibriert werden.

## Modulanschluss

| Pin | Signal | Funktion |
| --- | --- | --- |
| 1 | GND | Versorgung und Messreferenz |
| 2 | +3V3_SYS | ADS1115 und Identifikation |
| 3 | EEPROM_A0 | Slotabhängige EEPROM-Adresse |
| 4 | +5V | Eingang des 24-V-Boosts |
| 5 / 6 | I2C0 SDA / SCL | Wählbarer ADS1115-Bus; Identity-EEPROM fest |
| 7 / 8 | I2C1 SDA / SCL | Wählbarer ADS1115-Bus |
| 9 | AUX_GPIO1 | Nicht verwendet |
| 10 | AUX_GPIO2 | Boost-Enable |

SPI wird nicht verwendet. Eine zusätzliche SCT013-Eingangsschaltung
ist auf diesem Modul nicht implementiert.

## Konfiguration vor dem Einschalten

### Lage und tatsächliche Beschriftung (Rev 0.5)

![Originaler KiCad-PCB-Ausschnitt: JP5 und JP6 oben links, JP1 bis JP4 darunter](../../assets/images/analog-hydro-pressure/rev05-jumpers.svg)

Oberseite, **nicht gespiegelt**, Titel „AnalogHydroPressure, Rev 0.5“ oben.
Der Ausschnitt stammt direkt aus der PCB-Datei: `F.Cu`, `F.Silkscreen` und
`Edge.Cuts`. Rot zeigt Kupfer einschließlich Flächen, hell den Silkscreen;
die Farben sind Exportfarben, keine Aussage über die gefertigte Lötstoppmaske.
[Gesamte Platine in derselben Ansicht](../../assets/images/analog-hydro-pressure/rev05-top.svg).
Es wurden keine Pads, Beschriftungen oder Bauteile nachgezeichnet.

Links oben liegt **JP5**, darunter **JP6**. Beide haben drei waagerechte Pads
im Raster 1,3 mm: **1 links, 2 Mitte, 3 rechts**. Nur die äußeren Nummern
`1` und `3` sind im Silkscreen beschriftet. Darunter folgen die vier
zweipoligen Adressjumper **JP1, JP2, JP3, JP4 von oben nach unten**.
Deren Pads haben ebenfalls 1,3 mm Mittenabstand; durch die 180°-Drehung der
Footprints ist **Pad 2 links (gemeinsames ADDR), Pad 1 rechts (Adresssignal)**.
Die Hex-Werte `0x48` bis `0x4B` sind Werte auf **F.Fab**, nicht auf dem
Silkscreen. Auf der gefertigten Platine daher anhand der JP-Referenzen arbeiten.
Alle sechs Footprints sind als **Open** ausgeführt; die CAD-Datei gibt keine
bereits geschlossene Lötbrücke vor.

### I²C-Buswahl mit JP5 und JP6

JP5 wählt SDA, JP6 wählt SCL. Nachgewiesene Padnetze:

| Jumper | Pad 1, links | Pad 2, Mitte | Pad 3, rechts |
| --- | --- | --- | --- |
| JP5 | `I2C0_SDA`, J1.5 | `/SDA`, U2.9 | `/I2C1_SDA`, J1.7 |
| JP6 | `I2C0_SCL`, J1.6 | `/SCL`, U2.10 | `/I2C1_SCL`, J1.8 |

Beide Jumper gemeinsam auf denselben Bus setzen:

| Bus | JP5 (SDA) | JP6 (SCL) |
| --- | --- | --- |
| I2C0 | 1–2, links–Mitte brücken | 1–2, links–Mitte brücken |
| I2C1 | 2–3, Mitte–rechts brücken | 2–3, Mitte–rechts brücken |

Keine gemischte Buswahl und niemals alle drei Pads eines Jumpers verbinden:
Letzteres koppelt die beiden Mainboard-Busse. Zum Wechseln zunächst die alte
Brücke vollständig entfernen und auf Trennung prüfen, dann die neue setzen.
Bei offenen Jumpern fehlt die vollständige Busverbindung zum ADS1115.
Die Auswahl betrifft die Signale, nicht die 5-V-Versorgung.
Das optionale Identity-EEPROM U3 bleibt an I2C0 (SDA U3.5, SCL U3.6),
unabhängig von JP5/JP6.

### ADS1115-Adresse mit JP1 bis JP4

**Genau einen** der vier zweipoligen Jumper schließen; die anderen drei
bleiben offen. Alle linken Pads (Pad 2) sind bereits über
`/Analog/ADC_ADDR` mit U2.1 verbunden. Die Brücke verbindet dieses ADDR-Netz
mit dem jeweiligen rechten Pad (Pad 1):

| Jumper, von oben nach unten | ADDR-Verbindung nach Schaltplan und PCB | 7-Bit-I²C-Adresse |
| --- | --- | --- |
| JP1 | GND | `0x48` |
| JP2 | `+3V3_SYS` (VDD) | `0x49` |
| JP3 | `/SDA` des ausgewählten Busses | `0x4A` |
| JP4 | `/SCL` des ausgewählten Busses | `0x4B` |

Die vier Optionen sind Alternativen, keine binäre Codierung. Mehrere geschlossene
Jumper können Versorgung und Masse kurzschließen oder SDA/SCL festlegen bzw.
verbinden. Alle offen lässt ADDR undefiniert und ist keine gültige Konfiguration.
Bei `0x4A`/`0x4B` wird bewusst das lokale SDA-/SCL-Netz als Adressauswahl genutzt;
diese Verbindung nicht als versehentlichen Buskurzschluss bewerten.
Bei mehreren Modulen auf demselben Bus unterschiedliche ADC-Adressen wählen.
Die ADC-Adresse ist unabhängig von der optionalen Module-Identity-Adresse.

### Stromlose Prüfung der Lötbrücken

1. Alle Versorgungen einschließlich USB und Sonde trennen. Restspannung am
   24-V-Ausgang messen und vor Widerstandsmessungen abklingen lassen.
2. Unter Vergrößerung prüfen: genau eine geschlossene Adressbrücke; je eine
   Brücke an JP5 und JP6, beide auf demselben Bus. Keine Zinnreste zum dritten Pad.
3. Gewählte Brücken auf niederohmigen Durchgang prüfen. Die jeweils andere
   Busbrücke und die drei ungewählten Adressbrücken dürfen keine direkte
   Zinnverbindung haben. Halbleiter und Kondensatoren können die Messung
   beeinflussen; ein Durchgangspiepser allein beweist keine ungewollte Brücke.
4. Signalweg bis J1 prüfen: bei I2C0 U2.9 zu J1.5 und U2.10 zu J1.6;
   bei I2C1 U2.9 zu J1.7 und U2.10 zu J1.8. Bei JP3/JP4 die beabsichtigte
   ADDR-Verbindung berücksichtigen. Feine U2-Pins nicht mit der Prüfspitze brücken.
5. Versorgungsschienen gegen GND auf offensichtlichen Kurzschluss prüfen,
   ebenso I2C0 gegen I2C1 auf versehentliche direkte Verbindung.
6. Gewählten Slot, Bus und Adresse notieren. Erste Versorgung strombegrenzt,
   ohne Sonde und mit Boost-Enable LOW; anschließend auf genau diesem Bus nach
   der gewählten 7-Bit-Adresse suchen. Ein Scan ersetzt keine Lötstellenprüfung.

### Quellen und offene Punkte

Abgleich am 21. Oktober 2026 auf Basis von `main` **52d3ac84e99dfeb234e51a44360aa5a32fcdd3b1**
(Firmware **0.7.0**, Versionsänderung in `05d848f`). Geprüft wurden im Verzeichnis
`hardware/kicad/Modules/FullSize/AnalogHydroPressure/` der Hauptschaltplan mit
seinen Blättern `Analog.kicad_sch` und `24VBoost.kicad_sch` sowie
`AnalogHydroPressure.kicad_pcb`. Alle 14 Jumperpads stimmen zwischen der mit
KiCad exportierten Schaltplan-Netzliste und den PCB-Padnetzen überein.
Die PCB-Titeldaten nennen Revision 0.5; der Hauptschaltplan hat kein eigenes
Revisionsfeld. Die Revision der tatsächlich bestückten Platine muss deshalb
am Platinenaufdruck geprüft werden.

Die Abbildungen wurden mit KiCad CLI **10.0.5** erzeugt (im Repository-Stamm):

```sh
kicad-cli pcb export svg --layers F.Cu,F.Silkscreen,Edge.Cuts \
  --mode-single --page-size-mode 2 --exclude-drawing-sheet \
  -o docs/site/assets/images/analog-hydro-pressure/rev05-top.svg \
  hardware/kicad/Modules/FullSize/AnalogHydroPressure/AnalogHydroPressure.kicad_pcb
```

Der Jumperausschnitt nutzt dieselben SVG-Pfade mit ViewBox `0 0 37.9984 33`.
Dieser Abgleich ist eine gezielte Netz-/Geometrieprüfung, kein neuer vollständiger
ERC/DRC-Lauf und keine elektrische Freigabe. Die tatsächlichen Lötbrücken,
der gewählte Mini-0.8-Slot und bereits belegte Adressen sind noch am Aufbau zu
prüfen. Firmware 0.7.0 als Branch-Basis sagt noch keine fertige ADS1115-Anbindung zu.

### Boost-Enable

AUX_GPIO2 HIGH aktiviert den Boost, LOW deaktiviert ihn. R7 (100 kΩ) zieht den
Enable-Eingang nach GND.

| Mainboard / Slot | Boost-Enable |
| --- | --- |
| Mini A | GPIO13 |
| Mini B | GPIO14 |
| Weather A | GPIO13 |

!!! warning "Restspannung berücksichtigen"
    Auch nach dem Abschalten des Boosts kann C9 Restspannung halten.
    Vor Arbeiten die 24-V-Leitung messen. Die erste Inbetriebnahme erfolgt
    strombegrenzt und ohne angeschlossene Sonde.

## Sondenanschluss und optionale Positionen

J3 verbindet die Zweileiter-4–20-mA-Sonde. Bei Ersatzsonden Versorgung,
Polung und Anschlussbelegung anhand des jeweiligen Datenblatts prüfen.
Der optionale Messheader J2 führt GND, +24V, LOOP_RETURN und AIN0.

J2 bleibt DNP. Das Identity-EEPROM U3 (24LC32A-I/SN) mit seinem
100-nF-Abblockkondensator C1 nutzt I2C0 und die slotabhängige Adresse `0x52` oder `0x53`.

Ohne EEPROM ist der analoge Messpfad elektrisch funktionsfähig. Ohne gültigen
Modul-Descriptor kann die Firmware das Modul jedoch nicht identifizieren, seine
Kompatibilität prüfen oder modulabhängige Einstellungen daraus ableiten.
ADC-Anbindung und Boost-Ansteuerung müssen dann manuell konfiguriert werden;
passende Treiberunterstützung bleibt erforderlich.

## Bestückung und Inbetriebnahme

Die [PDF-Anleitung](../../assets/downloads/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.5.pdf)
enthält Bauteilwerte, Orientierung und den vollständigen Prüfablauf.

1. Feine IC-Pins, Diodenpolung und Bottom-Mount-Stecker prüfen; U3, C1 und deren Lötstellen prüfen.
2. Kurzschlüsse ausschließen; genau einen ADC-Adressjumper und JP5 und JP6 synchron auf den gewünschten I²C-Bus setzen.
3. AUX_GPIO2 zunächst LOW halten und ohne Sonde 5 V strombegrenzt zuführen.
4. 3,3-V- und 5-V-Versorgung prüfen; Boost anschließend gezielt einschalten.
5. 24-V-Ausgang, Schaltverhalten, Ripple und Temperatur prüfen.
6. ADS1115 auf der gewählten Adresse am ausgewählten I²C-Bus suchen.
7. Mit einer geeigneten Stromquelle 4, 12 und 20 mA prüfen und ADC-Rohwerte dokumentieren.
8. U3 auf I2C0 bei `0x52` (Slot A) oder `0x53` (Slot B) prüfen und gültigen, zum Modul passenden Descriptor kontrollieren. Die DuoRelay-Vorlage ist dafür ungeeignet; siehe [Provisioning](../../firmware/provisioning.md).
9. Versorgung unter Last prüfen und anschließend mit der vorgesehenen Sonde kalibrieren.

## Firmware-Anbindung

Die Hardware benötigt getrennt eine ADS1115-Messanbindung und die passende
Ansteuerung von AUX_GPIO2 für die Sondenversorgung. Module Identity aktiviert
weder ADC-Treiber noch Boost automatisch.

Die vorhandene Firmware-Dokumentation führt die ADS1115-Integration noch als
zurückgestellt. Diese Seite beschreibt deshalb den Hardware- und Prüfstand;
eine fertige Drucksensor-Konfiguration in der gemeinsamen Firmware ist damit
nicht zugesagt. Eine konkrete Anleitung folgt nach Abgleich des Firmwarestands
und Prüfung des vollständigen Messpfads.

## Fehlerbilder

| Beobachtung | Prüfen |
| --- | --- |
| Keine 24 V | AUX_GPIO2, 5-V-Versorgung und Boost-Bauteile |
| ADS1115 nicht erreichbar | 3,3 V, synchrone JP5/JP6-Buswahl, IC-Orientierung und Adressjumper |
| Messwert fehlt | Sondenschleife, Versorgung, Shunt und ADC-Kanal |
| Instabile Messwerte | Ripple, Masseführung, Steckkontakte und Sensorleitung |

## Prüfstand

Für den 28. September 2026 sind ERC ohne Fehler mit zehn bekannten Warnungen,
DRC ohne Verstöße und saubere Schaltplan/PCB-Parität dokumentiert.
Am 5. Oktober wurden Anschlussbelegung und Boost-Enable gegen Netzliste und
PCB-Padnetze abgeglichen. Dies ersetzt keine physische Boost-, Last-, Temperatur-,
EMV- oder Kalibrierprüfung; diese sind in den Unterlagen noch offen.

[Mainboards](../../mainboards/index.md) · [Firmware](../../firmware/index.md)

## Mit der Firmware verwenden

[Gemeinsame Firmware-Bedienung](../../firmware/index.md). Der ADS1115-Messpfad
ist weiterhin nicht als fertiger registrierter Sensor verfügbar; die allgemeine
Anleitung ersetzt keine Drucksensorintegration.
