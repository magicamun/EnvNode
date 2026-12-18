# E22-Carrier Rev. 0.2 interface

The [FullSize base](../../Modules/FullSize/SX1262-Remote/README.md) provides power, reset control, RF switching and host identification. The carrier contains no EEPROM. All references below are local to the carrier.

| J1 position | U2 interface |
| --- | --- |
| 1–5, 10–12, 20, 22 | GND on both copper layers |
| 6, 7, 8 | RXEN, TXEN, DIO2 |
| 9 | +3V3_SYS with local C1 and C2 |
| 13, 14, 15 | DIO1, BUSY, active-low NRST |
| 16, 17, 18, 19 | MISO, MOSI, SCK, active-low NSS |
| 21 | Mechanical key only. U2 ANT and J1.21 are separate open pads. |

From above, pin 1 is at the upper left and pin 22 at the upper right. Position 21 is the second from the top on the right. Check the square pad when working from below. Pitch is 2.54 mm, row spacing 25.4 mm, finished drill target 1.0 mm. Choose matching strip heights that clear the mounting screw under the carrier.

Verify continuity from each populated header contact to the corresponding U2 pad before insertion. Check for solder bridges and confirm isolation of J1.21 from U2.21. TXEN and DIO2 are joined on the base only.

KiCad 10.0.5 checks on 2026-12-17 found no ERC, DRC, open-pad or schematic parity issues. Physical fit, supply margin and radio performance remain to be tested.
