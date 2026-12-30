# EnvNode Flex Duo

EnvNode Flex Duo is an ESP32-DevKitC mainboard with two module slots, four I²C connectors and two ADC inputs.

## Current revision 0.12.0

[Assembly and bring-up guide (German, PDF)](../../../../docs/pdf/reference/EnvNode_Flex_Duo_Rev0.12.0_Anleitung.pdf)

Use [ORing Power 0.3](../../Power/ORing%20Power%200.3/README.md).
The 5 V and system supply jumpers are J11 and J12, respectively.
Disconnect all sources before moving jumpers. Use one supply at a time.
Physical acceptance is pending.

Slot A is J9 on the right, slot B is J10 on the left. R2 and R1 provide the respective 10 kΩ CS pull-ups.
J1–J4 are Qwiic connectors. J5–J8 switch the I²C pull-ups. U1 is the 24LC32, U2 the DevKit and U3 the power module.
The previous connector references below apply only to earlier revisions.

### Kit assembly for 0.12.0

ENK-00063 is the self-solder kit. The customer fits all parts and supplies
the ESP32-DevKitC. For the pre-assembled variant, use the following split.
Do not pack fitted components a second time.

| References | Quantity | Assembly |
| --- | ---: | --- |
| C1–C2, D1–D2, R1–R6, U1 | 11 | Top-side SMT. R1/R2 require 10 kΩ ±5%. Fit ENP-00222 (1%) for PCBA. The self-solder kit retains ENP-00094 (5%). |
| J1–J4 | 4 | Include the 1 mm Qwiic connectors in SMT to simplify assembly. |
| J5–J8, J11–J12 | 6 | Customer cuts ENP-00145 into six two-pin headers and fits the six ENP-00101 jumpers as required. |
| J9–J10, ADC1–ADC2, RST1, TP1 | 6 | Customer installs through-hole connectors. Keep RST1 (ENP-00132) and TP1 (ENP-00012) separate. |
| U2 | 1 | Cut two ENP-00004 sockets to 19 positions each. DevKit supplied by customer. |
| U3 | 1 | Customer solders the separately assembled ORing Power 0.3 module. No paste on the five carrier pads. |

DNP marks customer assembly in the PCBA export. The local U3 footprint
differs from the library in its paste layers. Check these after library
updates. Export with DNP exclusion enabled. Verify 15 top-side placements,
six BOM lines and 52 paste apertures. Check D1/D2 polarity and the
Semtech 1N4148W (C81598) SOD-123 package against the 1206 hand-solder lands before ordering.

## Historical revision 0.11.0

PCB **ENP-00205** is supplied in kit **ENK-00060** with ORing Power Classic 0.2.
See the [assembly and test guide](https://docs.envnode.de/mainboards/flex-duo/assembly/).
Physical acceptance of this revision is pending.

This revision follows Mini 0.10.0. TP1 now uses a vertical two-pin
JST-PH connector (2.00 mm pitch). Pin 1 is the diode-protected MB_GND
reference and pin 2 is MB_3V3_SYS. RST1 accepts the same plug.
Check the silkscreen before connecting either cable.

- **RST1**, two-pin JST-PH: **pin 1 GND, pin 2 ESP32 EN/CHIP_PU** (U3 pin 2).
  A normally open pushbutton between these contacts resets the fitted DevKit.
- **C2**, 100 nF, decouples the EEPROM supply. I²C pull-ups use removable jumpers.
- JST-SH MP mounting pads are explicitly tied to GND.
- For passive testing, remove the ESP32 and disconnect all power and provisioning.
  The reset pigtail tests both contacts; the 38-pin socket plus two references
  still use 40 input-adapter channels.

Module slots remain J1/J2; I²C connectors remain J7–J10.

The archived check report in `Documentation/Validation-0.10.0.json` applies only to Mini 0.10.0.

## Project Files

- `EnvNode Flex Duo.kicad_pro`
- `EnvNode Flex Duo.kicad_sch`
- `EnvNode Flex Duo.kicad_pcb`
- `SlotA.kicad_sch`
- `SlotB.kicad_sch`
- `ESP32Core.kicad_sch`
- `PCB.kicad_sch`
- `Power.kicad_sch`
- `ADC.kicad_sch`
- `Documentation/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.8.pdf`

KiCad lock and local preference files are working files and must not be committed.

## Revision 0.8

Revision 0.8 adds two top-entry 4-pin JST-PH connectors. Connector `ADC1` exposes GPIO34 / ADC1_CH6 and connector `ADC2` exposes GPIO35 / ADC1_CH7. Their shared pin order is GND, `+5V`, signal, `+3V3_SYS`.

GPIO34 and GPIO35 are input-only ESP32 pins without internal pull-up or pull-down resistors. They are not 5 V tolerant. The `+5V` connector pin is available only as sensor power; any signal returned to connector pin 3 must remain inside the ESP32 3.3 V input range. Firmware must not configure these resources as outputs.

Final checks on 2026-09-29: ERC has zero findings. PCB DRC with zone refill has no active violations or unconnected pads, and schematic/PCB parity is clean. The report contains 18 documented exclusions for known courtyard and silkscreen interactions; none concerns copper clearance, connectivity, or the new ADC nets.

## Revision 0.7

Revision 0.7 corrects I2C0 on both module slots to pin 5 SDA and pin 6 SCL, matching the module-interface specification and daughterboards. The corrected MainBoard connector design block is incorporated. Connector and mounting-hole positions are unchanged. AUX_GPIO1 remains GPIO33 in Slot A and GPIO32 in Slot B.

Final checks on 2026-09-28: ERC has zero findings; PCB DRC with zone refill has no unconnected pads or schematic/PCB parity issues. Two active silkscreen-over-solder-mask warnings remain at U2 pads 3 and 5; sixteen other findings are excluded in the project. This is not a zero-warning manufacturing release.

## Revision 0.6

Revision 0.6 restructures the mainboard around reusable hierarchical design blocks. The 5 V input protection, regulator, and 3.3 V source ORing are provided by the castellated `ORing Power` module (`U2`) instead of being assembled directly on the mainboard. The ESP32 core contains the `24LC32` mainboard-identity EEPROM (`U1`) on `I2C0` at address `0x50` on the `+3V3_SYS` supply. C1 (100 nF) is connected between `+5V` and GND and decouples the 5 V supply. The identity EEPROM has no separate local decoupling capacitor; this arrangement is identical on EnvNode Mini and EnvNode Weather.

The two module slots continue to implement the shared EnvNode module interface. Net ties set Slot A `EEPROM_A0` to GND and Slot B `EEPROM_A0` to `+3V3_SYS`, assigning the optional module EEPROM addresses `0x52` and `0x53`. Each I²C bus is available on two top-entry, four-pin JST-SH connectors. Individually configurable 4.7 kΩ pull-ups remain normally disconnected through solder jumpers.

The mainboard itself no longer carries a USB or raw 5 V input connector. Power is connected to the fitted ORing Power module; its assembly and input-source rules apply to the complete unit. The module's `+3V3_EXT` interface pin is intentionally not connected on this mainboard revision.

## Historical module GPIO assignment

| Slot | Pin 9 / AUX_GPIO1 | Pin 10 / AUX_GPIO2 | Pin 14 / SPI_CS |
| --- | --- | --- | --- |
| A | GPIO33 (ADC1_CH5) | GPIO13 | GPIO5 |
| B | GPIO32 (ADC1_CH4) | GPIO14 | GPIO27 |

AUX_GPIO1 supports digital input, digital output/PWM, or analog input while Wi-Fi is active. AUX_GPIO2 supports digital input and output/PWM; its ADC2 function is not available during Wi-Fi operation. GPIO4 and GPIO16 are now unconnected. Firmware slot mappings must follow this assignment.

Revision 0.7 slot wiring is I2C0 SDA on pin 5 and SCL on pin 6, matching AnalogHydroPressure and SX1262-Remote.

## Historical validation

Run schematic ERC and PCB DRC after every schematic, footprint, routing, zone, or rule change. Revision 0.8 still requires physical bring-up and production validation; the KiCad consistency checks do not replace electrical, thermal, EMC, ESD, or manufacturing tests. The current assembly and bring-up procedure is in `Documentation/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.8.pdf`.

See the [hardware overview](../../../../docs/Hardware.md), [module-interface specification](../../../../docs/EnvNode_Module_Interface_Hardware_Specification.md), and [board identity record](../../../../docs/BoardIdentityRecord.md).

## Connector reference illustrations (18 October 2026)

The assembly PDF now includes two additional connector-reference pages with actual
KiCad PCB/STEP renders of Mini ADC1 (4-pin JST-PH) and J5 (4-pin JST-SH), pin 1
markings, pin tables, and orientation guidance. These two views are representative
of all corresponding four-pin connectors on Mini and Weather, with the signal,
bus, reference name, and physical rotation determined by the individual connector.
The two-pin ORing Power input is outside this reference's scope.

See the [illustrated board guide](../../../../docs/site/mainboards/mini/index.md) and
[render sources, provenance, and model notices](../../../../images/envnode-mini/connectors/README.md).
Historical validation records are retained; the current board renderings and source fingerprints were refreshed on 18 October 2026.

## PCB patch 0.8.1 (18 October 2026)

This patch adds connector silkscreen labels and updates the PCB revision/date.
Electrical and mechanical geometry is unchanged from 0.8; footprint locks,
editor grouping and plot metadata may differ. Board Identity remains 0.8, with
no profile change or reprovisioning. The existing 0.8 guide remains applicable.
See the [revision convention](../../../../docs/BoardIdentityRecord.md).
Gerber jobs identify 0.8.1; generated Gerber directories remain ignored by Git.

## Assembly documentation refresh (18 October 2026)

The current guide now identifies PCB patch **0.8.1**, dated **18 October 2026**.
Its board renderings were generated from that exact working-tree PCB using the
shared ORing camera settings. Section 1.1 includes EnvNode article numbers and
ENK-00020 for the assembled ORing-Power Rev. 0.1 module. The source SHA-256
fingerprints were refreshed together with the images.

Board Identity remains **0.8**. Historical ERC/DRC results retain their original
dates; this documentation refresh did not perform a new electrical validation.
The existing Rev0.8 PDF filename is retained for stable download links.
Render sources and provenance: [images/mainboards](../../../../images/mainboards/README.md).
