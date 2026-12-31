# RainDetectorController 0.5.1 – Prototyp mit analoger Heizungsregelung

**Stand 31.12.2026.** Der Aufbau wartet auf fehlende Bauteile. Die Funktion
der analogen Regelung und die Eignung für die Fertigung sind noch offen.
Die PWM-Variante 0.4.1 bleibt in `main`.

Ziel ist, die nichtlineare Beeinflussung der Messfrequenz des Heads durch
die PWM-Heizung zu vermeiden. Der DAC7571 gibt über den OPA197 und den
BD139 den Heizstrom vor. Der DAC-Sollwert ist kein Messwert der Heizleistung.

## Anschlüsse der 0.5.1

Die [Projektstückliste](RainDetectorController.csv) folgt dem aktuellen PCB.
DNP kennzeichnet die von der Vorbestückung ausgenommenen Positionen.

| Referenz | Ausführung | Pin 1 | Pin 2 | Pin 3 | Pin 4 |
| --- | --- | --- | --- | --- | --- |
| GPIO1 | JST-PH, 4-polig, THT, DNP | GND | +5 V | RAIN_FREQ | +3,3 V |
| I2C1 | JST-SH, 4-polig, SMD, Qwiic | GND | +3,3 V | SDA | SCL |
| TP1 | Diagnose, 2,54 mm, DNP | DAC-Ausgang | Sollwert U3.3 | Emitter / Shunt | GND |

**Pin 2 hat an GPIO1 und I2C1 unterschiedliche Versorgungsspannungen.**
Der frühere PWM-Anschluss HEATER_EN entfällt. U2.6 (A0) liegt an GND,
die vorgesehene I²C-Adresse ist `0x4C`.

KiCad-Prüfung am 31.12.2026 mit den aktiven Projektregeln bestanden.
ERC und DRC ohne Meldungen, keine offenen Verbindungen oder Abweichungen
zwischen Schaltplan und PCB nach Neufüllen der Zonen im Speicher.

## Fehlerhistorie der beiden Aufbauten von 0.5

| Aufbau | Beobachtungen | Offene Ursache |
| --- | --- | --- |
| 1 | I²C-Kommunikation bestätigt. Bei 2,96 V an 3V3_SYS blieb VOUT trotz Sollwert bei 0 V. Zwischen VOUT und GND wurden 0 Ω gemessen. Beim Löten hatte es eine Brücke zwischen U2.1 und U2.2 gegeben. | Eine verbliebene Lötbrücke und ein interner Schaden am DAC ließen sich nicht unterscheiden. Beim Auslöten wurden DAC und Platine beschädigt. |
| 2 | Leiterbahnen einschließlich SDA und SCL vor der Bestückung geprüft. Nach dem Aufbau waren die Spannungen direkt an den DAC-Pins plausibel. Der DAC antwortete auch nach Wechsel des I²C-Ports nicht. | Ursache ungeklärt. Ein Defekt des zweiten DAC ist nicht nachgewiesen. |

Die beiden Fehlerbilder traten vor dem Nachweis der Heizungsfunktion auf.
Ein Vergleich mit der PWM-Regelung steht aus.

## Nächste Prüfung an 0.5.1

1. Vor dem Löten U2 anhand der Pin-1-Markierung, des Footprints und der
   Pads prüfen. Nach dem Löten VOUT und GND stromlos auf Kurzschluss prüfen.
2. Zunächst ohne Head und ohne 5-V-Heizversorgung die I²C-Antwort und
   anschließend VOUT an TP1.1 bei mehreren Sollwerten protokollieren.
3. Erst nach erfolgreichem DAC-Test Stromregelung und Erwärmung unter
   Last prüfen. Die [Laborhinweise zur DAC-Ansteuerung](../../../../docs/RainDetector.md)
   einschließlich des Verhaltens bei Reset und Busverlust beachten.
4. Bei gleichem Head und vergleichbaren Bedingungen Frequenz und Streuung
   trocken und nass messen. Heizung aus, PWM und analoge Regelung bei
   möglichst gleicher Heizleistung vergleichen.

## Historische Unterlagen zur Revision 0.5

Die [Aufbauanleitung](Documentation/RainDetectorController_Bestueckungs_und_Bringup_Rev0.5.pdf),
die [damalige Stückliste](Documentation/RainDetectorController-0.5.csv)
und die [Abbildungen](../../../../images/rain-detector/README.md) zeigen
die Stiftleisten der 0.5. Für 0.5.1 gilt die Anschlusstabelle oben.
Der [Schaltungsentwurf](Documentation/Linear-Heater-Design.md) und das
[Review](Documentation/Review-Linear-Heater-2026-11-12.md) dokumentieren
die Entwicklung der linearen Heizungsregelung.

# EnvNode RainDetector Controller — Revision 0.4

## Current mechanical revision - 2026-10-21

PCB **ENP-00138**, revision **0.4**, paired with RainDetectorHead **0.2**.
The outline is **62.12 x 54.52 mm** (Edge.Cuts centerline), enlarged for the
housing seal; mounting holes moved with the outline. The active C1 detector
geometry, J1/J2 positions/orientations and PCB pad-net assignments are unchanged
relative to the previous committed PCB. No electrical or firmware change follows
from this mechanical revision. The head C1 footprint identifier is
`RainDetector_Interdigitated_44.78x37.25mm_P0.51mm`.

![Current component/sensor side](../../../../images/rain-detector/RainDetectorController-Rev0.4-top.png)

![Current underside](../../../../images/rain-detector/RainDetectorController-Rev0.4-bottom.png)

Current guide: [Revision 0.4 assembly and bring-up](Documentation/RainDetectorController_Bestueckungs_und_Bringup_Rev0.4.pdf).
Structure, typography, ochre colors and component-table columns follow the
DuoRelay revision 0.3 assembly guide.
Native KiCad renders and source fingerprints: [render provenance](../../../../images/rain-detector/README.md).
The guide uses the new PCB article; kit/assembly records are awaiting the user's
update and were not modified here. Prior PDFs and the historical notes below
remain records of their respective revisions, not the current mechanical guide.
No new full ERC/DRC or physical qualification is claimed for the enlarged boards.

## Previous revision notes (historical)


ICM7555 frequency measurement front end at 3.3 V and AO3400A low-side heater
switch. Timing resistors are 10 kohms and 100 kohms; C1 is the 100 nF supply
bypass. The 5 V heater path uses 0.8 mm tracks and must supply approximately
417 mA for RainDetectorHead revision 0.1, in addition to other system loads.

J1/J2 2x2 sockets are on B.Cu, facing the head; controller components are on F.Cu
for access from the enclosure interior. The board is 62.12 x 44.12 mm.
See `../RainDetectorHead/README.md` for the complete mating table.

J3: 1 GND, 2 +5V, 3 HEATER_EN, 4 +3V3.
J4: 1 GND, 2 +5V, 3 RAIN_FREQ, 4 +3V3.
The supply pins are shared. J3/J4 are currently marked DNP in the schematic
and generated BOM; retain or change this deliberately for the intended
connector/assembly option. J1/J2 use BKL 10120957 (ENP-00116); mating height
still needs verification. The J3/J4 connection option remains separate.

`RainDetectorController.csv` is generated from the current schematic:

```sh
kicad-cli sch export bom --group-by Value,Footprint -o RainDetectorController.csv RainDetectorController.kicad_sch
```

Current assembly guide: `Documentation/RainDetectorController_Bestueckungs_und_Bringup_Rev0.3.pdf` (document date 2026-10-05).

Historical reference/bring-up PDFs remain in `../Raindetector/Documentation/`.
They are NOT revision 0.3 assembly guides. The old `../Raindetector/` project
remains as the previous prototype; local copied PDFs need not be duplicated
in version control.

## Validation

For each of the two projects, run from its directory:

```sh
kicad-cli sch erc -o /tmp/rain-erc.txt PROJECT.kicad_sch
kicad-cli pcb drc --schematic-parity --refill-zones -o /tmp/rain-drc.txt PROJECT.kicad_pcb
```

Replace PROJECT with RainDetectorController or RainDetectorHead. Checked with
KiCad 10.0.5. Standard project-disabled checks (such as missing courtyards)
remain as configured; these commands do not constitute fabrication approval.
The lab firmware in `lab/RainDetector-PCNT/` measures rising edges via ESP32
PCNT and reports raw frequency over Serial. No heater automation is included.

Final checks on 2026-09-14: both projects passed ERC and DRC with zero
errors/warnings, zero unconnected items and zero schematic parity issues.
The Head GND power flag and C1-only 0.10 mm clearance rule are included.

## Documentation verification — 2026-10-05

The current PCB outline is 62.12 x 44.12 mm and J1/J2 use 2x2 sockets. The BOM was regenerated to replace stale 1x4 entries. PCB pad nets and the exported schematic netlist match. On both current projects J2.1 is SENSE and J2.4 is HEATER-; verify mechanical contact alignment and mating height separately.

The historical 2026-09-14 ERC/DRC results predate the connector/outline changes committed on 2026-09-15 (0d3a50b). This documentation update does not repeat full ERC/DRC or physical testing. The PDF includes current source hashes, assembly orientation, connector tables, separate frequency/heater bring-up, and a measurement record.

Assembly table update, 2026-10-17: PDF page 2 now lists kit ENK-00006 and the
EnvNode article numbers, quantities and packages from `inventory/assemblies.rain.draft.json`
and `inventory/parts-preview.json`, including the PCB. J3/J4 remain DNP and are
not included as populated connectors. Other PDF pages remain unchanged;
their source hashes and validation statements retain their historical scope.
