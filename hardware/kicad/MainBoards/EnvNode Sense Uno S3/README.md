# EnvNode Sense Uno S3

## Current revision 0.1

[Assembly and bring-up guide (German, PDF)](../../../../docs/pdf/reference/EnvNode_Sense_Uno_S3_Rev0.1_Anleitung.pdf)

Use [ORing Power 0.3](../../Power/ORing%20Power%200.3/README.md).
The 5 V and system supply jumpers are J6 and J7, respectively.
Disconnect all sources before moving jumpers. Use one supply at a time.
Physical acceptance is pending.

Slot A is J5. R5 provides a 10 kΩ pull-up for CS_A. J1–J4 switch the I²C pull-ups.
U1 is the power module, U2 the 24LC32 and U3 the DevKit.

Use the ESP32-S3-DevKitC footprint with two 22-pin rows spaced 22.86 mm apart.
The 24LC32 uses I²C0 at 0x50. RST1 connects ground to CHIP_PU via an external button.
TP1 carries diode test points only. See the repository LICENSE.

| Interface | ESP32-S3 GPIO numbers in connector order |
| --- | --- |
| GPIO1–GPIO6 | 4, 21, 39, 40, 9, 18 |
| ADC1–ADC4 | 6, 7, 1, 2 |
| I²C0 / I²C1 (SDA, SCL) | 14, 15 / 16, 17 |
| SPI (MOSI, MISO, SCK, CS) | 11, 13, 12, 10 |
| Slot A AUX1, AUX2 | 5, 8 |

### Kit assembly for 0.1

ENK-00064 is the self-solder kit with PCB ENP-00210. The customer fits all
parts and supplies the ESP32-S3-DevKitC. For the pre-assembled variant, omit
the fitted parts from the loose components.

| References | Quantity | Assembly |
| --- | ---: | --- |
| C1, C3, D1–D2, R1–R5, U2 | 10 | Top-side SMT. R5 requires 10 kΩ ±5%. Fit ENP-00222 (1%) for PCBA. The self-solder kit retains ENP-00094 (5%). |
| I2C0_1–I2C0_4, I2C1_1–I2C1_4 | 8 | Include the 1 mm Qwiic connectors in SMT to simplify assembly. |
| J1–J4, J6–J7 | 6 | Customer cuts ENP-00145 into six two-pin headers and fits the six ENP-00101 jumpers as required. |
| J5, ADC1–ADC4, GPIO1–GPIO6, RST1, TP1 | 13 | Customer installs through-hole connectors. Keep RST1 (ENP-00132) and TP1 (ENP-00012) separate. |
| U3 | 1 | Fit two 22-position ENP-00211 sockets. DevKit supplied by customer. |
| U1 | 1 | Customer solders the separately assembled ORing Power 0.3 module (ENK-00061). |

DNP marks customer assembly in the PCBA export. The five U1 carrier pads
omit paste locally, causing a library footprint warning. Recheck after
library updates. Export with DNP exclusion enabled. Verify 18 top-side
placements, six BOM lines and 74 paste apertures. Check D1/D2 polarity
and the Semtech 1N4148W (C81598) SOD-123 package against the 1206 hand-solder lands before ordering.
