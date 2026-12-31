# EnvNode SD-Card Rev. 0.1.1

EnvNode-owned materials: LicenseRef-EnvNode-Use-and-Redistribution-1.0; see the
repository root LICENSE. Adafruit designs/adapters and KiCad models retain their
respective licenses; see `../../../Libraries/Adafruit-Breakouts/`.

FullSize carrier (38 x 64 mm) for the assembled **Adafruit MicroSD card breakout
board+ / product 254** (Reichelt DEBO MICROSD). J1 is the bottom-mounted 2x7
EnvNode module connector. U1 mounts on the top through a vertical 1x8, 2.54 mm
header soldered directly to the carrier; choose its height and supports together. U2 (24LC32,
SOIC-8) and C1 (100 nF, 1206) are on the front alongside R1 (10 kOhm, 1206).

## Single-sided assembly for 0.1.1

The EEPROM and bypass capacitor follow the FullSize Empty-THT 0.3.1 routing.
J1 and U1 remain customer-installed. See [Manufacturing.md](production/Manufacturing.md)
for the current export and the InvenTree comparison. The guide, render images
and kit records below refer to 0.1. The updated PCB article is pending.

## Purpose and scope

Optional field recording for Raindetector validation in real rain. Measurements
and diagnostics are evaluated externally. Normal measurement, MQTT and heater
control must remain functional without an SD card or on a storage error. The integrated firmware provides bounded diagnostic recording, not weather
analysis or historical aggregation.

## Connections

| U1 pin | Function | J1 / carrier connection |
| --- | --- | --- |
| 1 | 5V_IN | J1.4, +5V |
| 2 | 3V3_REG | Deliberately unconnected; onboard regulator output |
| 3 | GND | J1.1 |
| 4 | CLK | J1.13, SPI_SCK |
| 5 | DO / MISO | J1.12, SPI_MISO |
| 6 | DI / MOSI | J1.11, SPI_MOSI |
| 7 | CS | J1.14, slot-specific SPI_CS |
| 8 | CD | J1.9, AUX_GPIO1; R1 = 10 kOhm to +3V3_SYS |

Do not join U1.2 to +3V3_SYS. I2C0 connects U2 for identification at 0x52 in
slot A or 0x53 in slot B; A1 is HIGH, A2 LOW, A0 follows J1.3. C1 decouples
+3V3_SYS locally. I2C1 and AUX_GPIO2 are unused. CD is a mechanical contact:
Adafruit documents LOW without a card and HIGH with a card; verify the actual
socket's polarity.

## Assembly and bring-up

[Bestückungs- und Bring-up-Anleitung Rev. 0.1](Documentation/SD_Card_Bestueckungs_und_Bringup_Rev0.1.pdf)

Follow the existing [module interface specification](../../../../../docs/EnvNode_Module_Interface_Hardware_Specification.md).
The overlap of U1 and H1 is intentional. Fit/check the H1 fastening before
installing U1; ensure insulated mechanical clearance beneath the breakout.
The four U1 support holes are 2.2 mm (#2 hardware), not M2.5. H1/H2 are 2.7 mm
for M2.5 hardware. Spacer dimensions must match the actual connector stack.
The model views show the carrier without U1, which has no 3D model assigned.

Local `sym-lib-table` and `fp-lib-table` point to libraries in this checkout.
The canonical guide is `docs/site/modules/sd-card/index.md`. MkDocs and the shared
PDF template generate the web download; `tools/build_sd_card_bringup.py` exports
the same PDF to the historical hardware-tree path (or use `--from-site` with a
reviewed build). It checks source/PDF digests before export. Reviewed KiCad
render images remain beside the PDF; rerender them after a PCB revision.

## InvenTree parts - 20 October 2026

The following parts were checked against the live InvenTree catalogue. Quantities
are per module; no stock receipts, consumption or orders were booked.

| Position | Qty | Part | Description |
| --- | ---: | --- | --- |
| U1 | 1 | [ENP-00136](http://inventree.thielemann.intern/web/part/133/details) | Adafruit MicroSD card breakout board+ (254); Reichelt DEBO MICROSD |
| PCB | 1 | [ENP-00137](http://inventree.thielemann.intern/web/part/134/details) | SD-Card PCB Rev. 0.1, unpopulated, 38 x 64 mm |
| U2 | 1 | ENP-00102 | 24LC32 / 24LC32A, SOIC-8 |
| C1 | 1 | ENP-00006 | 100 nF X7R, 1206 |
| R1 | 1 | ENP-00018 | 10 kOhm, 1206 |
| J1 | 1 | ENP-00059 | 2x7, 2.54 mm, vertical bottom-mount header |
| U1 header | included in U1 | ENP-00019 only as replacement | 1x8, 2.54 mm, straight header; not a separate BOM line |

Mount U1 directly through the 1x8 header; no additional socket is planned.
Adafruit specifies the unattached header as included with product 254. The BOM
therefore counts it within ENP-00136, not again as ENP-00019. Check delivery
contents before assembly. One mainboard mounting set belongs to the sales kit:
ENP-00164 (M2.5 x 10 mm spacer), ENP-00165 (M2.5 x 8 mm screw) and ENP-00166
(M2.5 nut), quantity one each. The M2 fasteners and 2–3 mm spacers for mounting
U1 remain to be selected and will be added later. The microSD card itself is not
part of the kit; initial tests used a SanDisk Ultra 8 GB / FAT32.

ENP-00136 and ENP-00137 were newly created. The initial supplier entry was Reichelt. The user subsequently selected DigiKey
for the same original Adafruit 254; the current supplier/manufacturer links
should be verified in InvenTree before procurement. Existing standard-part
records were reused. No live InvenTree changes were made during this documentation update.

### Kit and BOM

[ENK-00022 - EnvNode SD-Card Bausatz Rev. 0.1](http://inventree.thielemann.intern/web/part/135/bom)
is a loose-parts kit in category Kits, configured like the other module kits
(assembly/component, not purchased as a complete kit). Its BOM was created,
checked and marked validated in InvenTree on 20 October 2026:

| Ref. | Part | Qty |
| --- | --- | ---: |
| PCB | ENP-00137 | 1 |
| U1 | ENP-00136 | 1 |
| U2 | ENP-00102 | 1 |
| C1 | ENP-00006 | 1 |
| R1 | ENP-00018 | 1 |
| J1 | ENP-00059 | 1 |

The header is included with U1. The validated live BOM additionally contains
one each of ENP-00164, ENP-00165 and ENP-00166 for mainboard mounting.
The still-unselected M2 hardware for U1 remains a later addition. The microSD
card is separate accessory/test equipment. BOM validation records the checked
parts list, not completion of a physical build or field qualification.

## Verification - 20 October 2026

KiCad 10.0.5: DRC with zone refill and schematic parity check returned 0
violations, 0 unconnected pads, 0 footprint errors and 0 parity issues. ERC:
0 errors, 6 warnings (three unused interface labels and three mixed local/global
labels). See `Documentation/SD_Card_ERC_Rev0.1.txt` and
`Documentation/SD_Card_DRC_Rev0.1.txt` for the recorded check settings/results.
This is a CAD review, not a completed physical bring-up or field validation.

## Initial SPI breakout diagnostic

SD access is included in the normal `esp32dev` / Default firmware. Select and
enable the wired slot on the SD page; the read/write diagnostic is an explicit
button and no longer runs at startup. See the
[SPI bring-up procedure](../../../../../docs/SdCardSpiBringup.md) for wiring,
build selection, expected logs and limitations. Physical read/CD validation is
confirmed, including the 4096-byte write/read comparison. The web directory page is
physically validated. File download and confirmed deletion were also physically
confirmed working on 2026-10-26. Explicitly confirmed FAT32 formatting is now
available and was also confirmed working on the Mini on
2026-10-26.

Buffered system-log recording and shared SD ownership are implemented in the
Default build. Recording, download rotation, hotplug writing recovery and reset
persistence have been physically confirmed. The assembled module, automatic slot-A detection alongside DuoRelay in slot B,
directory browsing, typed diagnostic recording and complete diagnostic-file
download were physically confirmed on 2026-11-03. The writer retains over 6 KB
of measured stack reserve. HTTP response sending still occasionally takes about
2–2.5 seconds; this remains a separate issue.

The public integrated release is **EnvNode 0.8.7**; see the
[SD operating guide](../../../../../docs/site/firmware/sd-card.md) and
[firmware downloads](https://docs.envnode.de/firmware/downloads/).
The dedicated module profile declares runtime minimum 0.8.6. Driver support is
checked independently: older builds of that version may provision the profile
but cannot operate it without the SD driver. See
[diagnostic producer API](../../../../../docs/DiagnosticRecording.md) for using
the recorder without depending on SPI/FAT or modifying the SD driver.

## Open work

- [x] Create U1 and PCB parts in **InvenTree** and identify the existing standard parts.
- [x] Create and validate **ENK-00022** with its six-position InvenTree BOM.
- [x] Add one each of ENP-00164, ENP-00165 and ENP-00166 to ENK-00022 and
  revalidate the live BOM.
- [ ] Select and add the two M2 screws, two 2–3 mm M2 spacers and required M2
  nuts for fastening U1 to the carrier.
- [ ] Link Adafruit as the separate manufacturer record for U1.
- [x] Assemble and verify module identification, SPI access and 4096-byte write/read cleanup.
- [ ] Complete the electrical measurement/power record for field qualification.
- [x] Define, publish and support the dedicated SD-Card 0.1 module profile.
- [x] Implement bounded asynchronous diagnostic recording/export and test
  queue/backoff/retention failure policies; physical recording, restart and
  diagnostic download confirmed. Long-duration field qualification remains below.
- [ ] Qualify the selected card, power budget, timestamp source and enclosure
  under the actual outdoor installation conditions.

## Original documentation

- https://www.adafruit.com/product/254
- https://learn.adafruit.com/adafruit-micro-sd-breakout-board-card-tutorial/download
- https://learn.adafruit.com/adafruit-micro-sd-breakout-board-card-tutorial/arduino-wiring

## Product documentation assets

The selected shop revision is `sd-card-0.1` in `docs/board-views.yml`, sourced
from this main checkout. Eight deterministic assembled/bare views and their
manifest live under `docs/site/assets/product-boards/sd-card-0.1/`. U1 has no
3D model and is absent from assembled renders. Kit-content and physical
reference photos remain outstanding; renders do not establish shop release
or the physical contents of a delivery. The mainboard mounting set is included
in the live BOM; U1 mounting hardware remains open.
The microSD card is not included.
