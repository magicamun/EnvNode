# EnvNode AnalogHydroPressure - Revision 0.6

## Rev 0.8 · LM2577-Boost in Entwicklung

Der Schaltplan verwendet den LM2577T-ADJ/LF03 (TO-220-5) für nominal 24 V
bei bis zu 35 mA Gesamtlast als Entwurfsziel. Der Boost läuft, sobald +5 V
anliegen. Der bisherige EN-Pfad über AUX_GPIO2 ist im Rev-0.8-Schaltplan
entfernt. Die GPIO-Abschaltung folgt nach Prüfung der Boost-Stufe.

Die PCB-Datei enthält als Basis das Layout von Rev 0.7. In KiCad das PCB aus
dem Schaltplan aktualisieren, dann die Boost-Bauteile platzieren und neu
routen. Die Leistungsschleife U3–D2–C7 möglichst kurz halten, C5 direkt an
VIN und GND setzen und FB vom SW-Knoten fernhalten. Vor der Fertigung
müssen Abschaltung, Layout und DRC abgeschlossen sein.

Für die erste Messung den Boost strombegrenzt speisen und bei Leerlauf,
etwa 4 mA, 19,4 mA und knapp 35 mA prüfen. Beim Einschalten und bei
Lastwechseln die lokale 5-V-Schiene und den 24-V-Ausgang beobachten.

J7 schaltet den übernommenen 1,2-kΩ-Prüfwiderstand R7 zu. Bei 24 V zieht er
rund 20 mA und setzt rund 0,48 W um. J7 für den Sondenbetrieb offen lassen.
Für Dauertests die Belastbarkeit des konkret bestückten R7 prüfen oder
einen externen Lastwiderstand mit mindestens 1 W verwenden.

EnvNode-owned documentation follows the root LICENSE.

FullSize daughterboard for a two-wire 4-20 mA pressure probe. KiCad sources and
PCB revision: 0.6. Firmware branch: feature/analog-hydro-pressure, synchronized
with main c20fdf3 (0.8.7); ADC and boost test integration followed on this branch.

## Current documentation

- [Assembly, configuration and bring-up](../../../../../docs/site/modules/analog-hydro-pressure/index.md)
- [Printable Rev 0.6 guide](../../../../../docs/pdf/reference/AnalogHydroPressure_Rev0.6_Anleitung.pdf)
- [Source hashes and design-check report](../../../../../docs/site/modules/analog-hydro-pressure/index.md#quellenstand)
- [Historical Rev 0.5 guide](Documentation/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.5.pdf)

## Configuration

J3 is the bottom-mounted 2x7 module connector. J1 selects ADC SDA; J2 selects
ADC SCL. Both use pins 1-2 for I2C0 or 2-3 for I2C1. Never mix bus selections.
The U1 identity EEPROM remains on I2C0: 0x52 in slot A, 0x53 in slot B.

J6 is a 2x4 address header. Fit exactly one shunt across 1-2 (0x48), 3-4 (0x49),
5-6 (0x4A), or 7-8 (0x4B). In top view with the title at the top, these are
0x4B, 0x4A, 0x49, 0x48 from left to right. Change shunts with all power removed.

## Rev 0.6 changes

Solder jumpers replaced by 2.54 mm pin headers. L1 is Bourns SDR1005-R68ML,
0.68 uH (InvenTree ENP-00140), using
EnvNode-Footprints:L_Bourns_SDR1005_HandSolder. The shunt R1 uses a 10.16 mm
THT footprint. Boost layout and feedback were regrouped; the SW net is 0.5 mm.
U3 is the LT8330; R3/R4 set approximately 24 V. R5 pulls enable low.
J3.10/AUX_GPIO2 drives U3.4; Mini A GPIO13, Mini B GPIO14.

J4.1 is +24 V, J4.2 LOOP_RETURN. Optional J5 exposes GND, +24 V, LOOP_RETURN,
AIN0 on pins 1-4. U2 is the ADS1115, U1 the underside identity EEPROM.
D2 is specified as Diodes Incorporated B260S1F-7, ENP-00106, Schottky
60 V / 2 A, SOD-123F (body code B26). Cathode band: pad 1 / +24V;
anode: pad 2 / SW. The schematic symbol value remains generic D_Schottky.
Manufacturer: https://www.diodes.com/datasheet/download/B260S1F.pdf

The LT8330 symbol and new L1 footprint live in ../../../Libraries/.
The old slide-switch footprint is not used by this revision.

## Validation and limitations

2026-10-22: DRC with in-memory zone refill and schematic parity: zero violations,
zero unconnected items, zero parity issues. ERC: zero errors, ten known warnings.
See the review record for ignored checks and source hashes. No source files
were modified by these checks. At that review, physical tests were still outstanding. The measured
2026-11-05 status below supersedes that historical bring-up status. PCB fabrication was reported
by the user; the uploaded fabrication package was not independently audited.
The earlier review did not implement firmware or deploy the website. The current test firmware and physical results are recorded below.

## Bring-up status - 2026-11-05

User-confirmed: EEPROM at 0x52 in slot A and Rev.0.6 provisioning; ADS1115
reachable in all eight bus/address jumper combinations. Current route I2C1,
0x49; raw 3 = 0.375 mV, config 0xC383, fault none without probe.
Completed boost stage: about 5 V disabled, 23.9 V enabled without load,
return toward 5 V in about 1-2 seconds after OFF/timeout.
Load, ripple, thermal, measurement accuracy and probe calibration remain open.
Probe is to be connected last, then compared with the old measurement at known
immersion depths. Next test: 1.2 kohm / at least 1 W supply load.

Canonical guide: docs/site/modules/analog-hydro-pressure/index.md (repository
root); generated PDF: docs/pdf/reference/AnalogHydroPressure_Rev0.6_Anleitung.pdf.
Firmware test procedure: docs/bringup/AnalogHydroPressure-Rev0.6.md.
The branch now implements configurable ADS1115 AIN0 voltage acquisition and a
30-second manual boost test with OFF and an independent ESP32 timer. It does
not yet provide calibrated probe pressure/level or automatic probe supply.
Next-revision proposal: jumper-selectable test load; not implemented in Rev.0.6.
