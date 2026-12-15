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
