<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B12 – Nicht angeschlossene GPIOs der Classic-Boards

**GPIO 15 ist bei Mini 0.8, 0.9, 0.10 und Flex Duo 0.11 widersprüchlich beschrieben.**
Die vier Profile bieten den Pin als digitalen Ein- und Ausgang mit Interrupt
und internem Pull-up an. Sockelkontakt 23 ist im zugehörigen PCB-Stand jeweils
als `unconnected-(U3-MTDO{slash}GPIO15{slash}ADC2_CH3-Pad23)` gekennzeichnet.
Eine Freigabe in der Firmware belegt daher keine nutzbare Verbindung auf der
Trägerplatine. Vor einer Änderung der Profile ist zu klären, ob der Pin am
gesteckten Modul separat genutzt werden soll. B12 ändert keine Freigaben.

Die acht Profile mit Sockeldaten weisen jeweils GPIO **0, 1, 2, 3, 6, 7, 8,
9, 10, 12 und 15** als nicht angeschlossen aus. Für Mainboard 0.3 fehlen
Sockeldaten. Die vier Konflikte in den Profilen sind unabhängig von den
bereits bekannten Tester-v1-Dateiabweichungen.

## GPIO-Matrix nach Boardrevision

Der [Generator](../firmware/scripts/generate_hardware_profiles.py) liest
ausschließlich ausdrücklich benannte GPIOs in `unconnected-(...)`-Netzen
unter `testing.socket`. Er vergleicht sie mit allen Rollen aus der
[B10-Matrix](FirmwareArchitectureB10.md), einschließlich I²C, SPI und
Modulsteckplätzen. Aufdrucke, Kontakt- und Padnummern sowie Aliase ohne
GPIO-Nummer wie `CMD` dienen nicht zur Zuordnung.

Ein Fragezeichen lässt den Anschlussstatus offen. Auch bei einer im Profil
definierten Rolle bestätigt die Auswertung keine elektrische Verbindung.
P1 bis P9 sind unter der Tabelle aufgelöst.

| GPIO | P1 | P2 | P3 | P4 | P5 | P6 | P7 | P8 | P9 |
| ---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| 0 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 1 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 2 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 3 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 4 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 5 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 6 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 7 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 8 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 9 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 10 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 11 | ? | ? | ? | ? | ? | ? | ? | ? | ? |
| 12 | ? | NC | NC | NC | NC | NC | NC | NC | NC |
| 13 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 14 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 15 | ?+P | NC | NC+P | NC | NC+P | NC+P | NC | NC+P | NC |
| 16 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 17 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 18 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 19 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 20 | ? | ? | ? | ? | ? | ? | ? | ? | ? |
| 21 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 22 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 23 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 25 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 26 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 27 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 32 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 33 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 34 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 35 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 36 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |
| 37 | ? | ? | ? | ? | ? | ? | ? | ? | ? |
| 38 | ? | ? | ? | ? | ? | ? | ? | ? | ? |
| 39 | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P | ?+P |

- **P1** `mainboard-0.3` (keine Sockeldaten)
- **P2** `weather-0.2-pcb0.2.1` (11 NC-GPIOs)
- **P3** `mini-0.8-pcb0.8.1` (11 NC-GPIOs)
- **P4** `weather-0.3-pcb0.3.0` (11 NC-GPIOs)
- **P5** `mini-0.9-pcb0.9.0` (11 NC-GPIOs)
- **P6** `mini-0.10-pcb0.10.0` (11 NC-GPIOs)
- **P7** `weather-0.4-pcb0.4` (11 NC-GPIOs)
- **P8** `flex-duo-0.11-pcb0.11.0` (11 NC-GPIOs)
- **P9** `sense-uno-0.5-pcb0.5` (11 NC-GPIOs)

NC = ausdrücklich unbeschaltet, ? = kein eindeutiger NC-Nachweis, +P = im Profil belegt. **NC+P** kennzeichnet einen Widerspruch.

## Abgleich mit den PCB-Quellen

Für jede Revision mit Sockeldaten wurde die in `testing.source` genannte
KiCad-Datei anhand von `testing.sha256` im Git-Verlauf geprüft. Alle 88
GPIO-NC-Netznamen wurden in den jeweiligen Quelldateien gefunden. Die
Aussage gilt für diese Stände. Bei Flex Duo und Sense Uno weichen die
Datei-Hashes im aktuellen Checkout von den Profilangaben ab. Auch diese
beiden PCB-Dateien kennzeichnen GPIO 15 an Pad 23 als unverbunden (Flex Duo
U2, Sense Uno U3).

| Profile | PCB-Commit | Zuordnung |
| --- | --- | --- |
| P1 | unbekannt | `testing` ist null |
| P2, P3 | `2e361d73cf` | per SHA-256 ermittelt |
| P4, P5 | `98704fb245` | `sourceCommit` geprüft |
| P6 | `646114412e` | `sourceCommit` geprüft |
| P7 | `e12484ff4e` | `sourceCommit` geprüft |
| P8, P9 | `7caccaa703` | per SHA-256 ermittelt |

## Wiederholung im Verzeichnis firmware

```sh
python3 -B scripts/generate_hardware_profiles.py --gpio-nc-matrix
python3 -B test/tools/test_gpio_profiles.py
python3 -B scripts/generate_hardware_profiles.py --check-gpio-nc
```

Die beiden neuen Generatoroptionen schreiben keine Profildateien. Die erste
liefert die Markdown-Matrix auf stdout. Die letzte meldet die vier Konflikte
auf stderr und liefert dafür Exitcode 1. Bei der normalen Generierung werden
die Konflikte als Warnungen ausgegeben. Unbekannte Anschlüsse lösen keine
Sperre aus. Die bisherige Option `--gpio-matrix` bleibt unverändert.

## Speichervergleich

Baseline ist B11 (`1f0c2dc`). Alle Werte in Byte, beide Läufe mit
espressif32 7.0.1, Board esp32dev und identischem Partitionslayout.
Lokale Protokolldateien führten in beiden Läufen zur Kennung mit `.dirty`.

| Anwendung | Messgröße | Baseline | B12 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683589 | 1683589 | 0 |
| EnvNode | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

## Regressionen

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) und die
[Profilprüfungen aus B10](FirmwareArchitectureB10.md) liefen vor und nach B12.
Die B10-Matrix und die SHA-256-Werte aller 89 Generatorausgaben blieben gleich.
Die neun Profil-JSONs und neun EEPROM-PortMaps entsprechen ihren Katalog-Hashes.
Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1` blieben
unverändert und wurden wie in B10 ausgeklammert.

| Prüfung | Baseline | B12 |
| --- | ---: | ---: |
| EnvNode native | 691/691 | 691/691 |
| Tester native | 119/119 | 119/119 |
| Python-Profiltests | 7/7 | 11/11 |
| Browser-Skripte | 6/6 | 6/6 |
| DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |
| Strenge NC-Prüfung | noch nicht vorhanden | 4 offene Konflikte |

Keine elektrische Prüfung auf Hardware, keine Messung des Laufzeit-Heaps,
kein Flashvorgang und kein Release.
