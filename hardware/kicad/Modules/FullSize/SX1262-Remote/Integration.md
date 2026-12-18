# SX1262-Remote Rev. 0.3 on Sense Uno S3 Rev. 0.1

This FullSize host board accepts one [E22-Carrier Rev. 0.2](../../../Adapter/EBYTE%20E22-Carrier/Integration.md). U2 belongs to the carrier. J1 in the table below is the base connector. See [assembly](README.md#assembly) and the [BOM](BOM.csv).

The direct-mount Rev. 0.1 files are preserved at commit 6d25067. Rev. 0.3 uses 1.0 mm drills at J2. Keep the two M2.5 supports, screws and antenna separate from the electronic parts count.

## Slot A fit and wiring

With both PCB front views upright, translate module coordinates by (−2.469, +43.848) mm. The 38 × 64 mm outline coincides with the host guide from (115.31, 76.11) to (153.31, 140.11). J1 pad 1 lands on J5 at (126.69, 81.19). All 14 centers match, increasing by 2.54 mm along X for each pair with even pins below odd pins. Both 2.7 mm holes align at X 134.31 and Y 103.11 / 135.11 mm. Check actual stack height, J2/J3 clearance, cable bend and enclosure on a sample.

| J1 / J5 | Sense Uno S3 | Module |
| --- | --- | --- |
| 1 / 2 | GND / +3V3_SYS | Common return / sole supply |
| 3 / 4 | GND / +5V | EEPROM A0 low / unused |
| 5 / 6 | GPIO14 / GPIO15 | I2C0 SDA / SCL |
| 7 / 8 | I2C1 SDA / SCL | Both unused |
| 9 / 10 | GPIO5 / GPIO8 | U2 DIO1 / BUSY |
| 11 / 12 | GPIO11 / GPIO13 | MOSI / MISO |
| 13 / 14 | GPIO12 / GPIO10 | SCK / active-low CS |

Host J7 must connect the ORing output to SYS. Verify 3.3 V at U2 pin 9 before operation. Host R5 and module R2 provide 5 kΩ combined CS pull-up. Host R1/R2 provide 4.7 kΩ I2C0 pull-ups. U3 24LC32 has A2:A1:A0 = 010 and WP low, giving 0x52 alongside host 0x50. Reserve 0x41 for PCA9536D and check external devices for conflicts. Populate U3 and its bypass and verify a valid module descriptor by readback. Driver support is unverified.

U1 IO0 resets U2 pin 15 through the NRST net with R1 pull-up. Check DIO1 and BUSY at JDBG1 pins 7/8. Check U2 pin 8 driving TXEN (7) and Q1 BC817 inverting it for RXEN (6) at JRF1 pins 1/2. Confirm against the [E22 pin table](https://cdn.ozdisan.com/ETicaret_Dosya/735928_146133.pdf#page=7) for the purchased module.

## Release checks

KiCad 10.0.5 on 2026-12-17 found no active DRC violations, open pads or parity errors on the base. ERC reported only three isolated labels on unused J1 pins 4, 7 and 8. The eleven existing silk height exclusions cover ten 0.4 mm JDBG1 labels and the 0.7 mm JRF1 legend. Use the layout to confirm pin numbers.

Complete the [bench protocol](../../../../../docs/bringup/SX1262-Remote-Rev0.3.md) before functional release. Record whether the optional base C2 was fitted.
