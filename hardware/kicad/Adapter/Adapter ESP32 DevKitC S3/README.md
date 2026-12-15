# ESP32-S3 DevKitC test adapter — revision 0.1

EnvNode-owned material: see the repository LICENSE.

## Mechanical compatibility

J3 and U3 on Sense Uno S3 revision 0.1 both use two rows of 22 contacts
at 2.54 mm pitch with 22.86 mm between row centers. Physical fit and
commissioning remain to be verified.

## Measurement inputs

U4, U5 and U6 multiplex 46 measurement inputs.

| Connector | Pins | Signals |
| --- | --- | --- |
| J3 left | 1 through 22 | L01 through L22 |
| J3 right | 44 down to 23 | R01 through R22 |
| TP1 | 1 / 2 | MB_GND / MB_3V3_SYS |

Use the 44-contact pin mapping above. The Classic DevKitC adapter 0.3
firmware profile has a different channel map.

J1 connects to the [Test Controller](../../MainBoards/Test-Controller/README.md).
Supply the adapter through J1. Keep the measurement inputs isolated from
adapter supply ground. Remove the target DevKit and disconnect all target
power before passive testing.
