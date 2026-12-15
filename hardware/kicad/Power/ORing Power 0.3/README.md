# ORing Power 0.3

[Assembly and bring-up guide (German, PDF)](../../../../docs/pdf/reference/ORing_Power_Rev0.3_Anleitung.pdf)

The 39 × 11 mm module takes regulated 5 V at J1 (pin 1 GND, pin 2 +5 V).
Use the Rev. 0.3 carrier. The two isolation jumpers are on the mainboard.
The standalone KiCad project retains the original S3 library identifiers.

| U2 pad | Net | Connection |
| --- | --- | --- |
| 1 | GND | Common return |
| 2 | +5V | J1.2 and regulator input |
| 3 | +3V3_DEVKIT | DevKit supply before D2 |
| 4 | +3V3_EXT | LM3940 output before D1 |
| 5 | +3V3_SYS | Shared output after D1/D2 |

Test the module separately before mounting. Check C4 against the [LM3940 output capacitor requirements](https://www.ti.com/lit/ds/symlink/lm3940.pdf).
Physical qualification is pending. See the repository LICENSE.
