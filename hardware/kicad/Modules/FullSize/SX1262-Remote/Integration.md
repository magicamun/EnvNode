# SX1262-Remote Rev. 0.1 on Sense Uno S3 Rev. 0.1

Engineering review, 2026-12-15. Prototype candidate only. This is the host radio board. The STM32 remote and Flex Duo S3 are outside this review.

## Revision and assembly

The initial commit a17f09b already paired README 0.3 with PCB 0.1. Both f7e1289 and 4ce7ff3 retained PCB 0.1. Draft ef01923 has 0.1 in both title blocks and uses the PCB revision variable on silk. Use 0.1 for this lot and record the Git commit to distinguish earlier layouts. Preserve main's black solder mask on both sides and its project library tables.

[BOM.csv](BOM.csv) groups 15 schematic placements per board by value and footprint, excluding H1/H2. Map IPNs and approved MPNs before InvenTree import. Confirm tolerances, ratings, E22 variant and connector heights. Decide whether to populate JDBG1 and JRF1 before ordering. Budget the PCB, two M2.5 supports, fasteners and antenna separately. Fit J1 underneath. JRF1 exposes switch logic, never an antenna feed. Use one [antenna option](README.md#antenna-options).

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

KiCad CLI 10.0.5 on main base f40d833 with the integrated module. Run sch erc and pcb drc --schematic-parity on both projects, adding --refill-zones for the module. Both passed with zero active DRC violations, open pads or parity errors. Host ERC was clean. Module ERC had zero errors and three isolated labels on intentionally unused J1 pins 4, 7 and 8.

- Before PCB lot release, obtain fabricator acceptance or enlarge the excluded front silk labels. DRC with --severity-all shows ten 0.4 mm JDBG1 labels and one 0.7 mm JRF1 legend against a 0.8 mm minimum. Verify final plots and connector polarity.
- Before series assembly, check mechanical fit and BOM selections above. Scope SYS at U2 with simultaneous host and maximum intended TX load on each supply path. Record voltage minima, ripple and resets against component limits. C2 alone does not establish supply margin.
- Verify EEPROM discovery, reset, SPI, BUSY, IRQ, complementary RF switching and TX/RX with the final antenna in the enclosure before functional release. No physical tests or firmware changes were performed.
