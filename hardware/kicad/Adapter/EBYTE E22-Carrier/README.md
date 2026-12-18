# EBYTE E22-Carrier Rev. 0.2

InvenTree assembly ENK-00067 uses bare PCB ENP-00216. J1 is counted by raw contact position, including the pin removed for keying.

The 30 × 30 mm carrier holds U2 (E22-900M22S), C1 (100 nF) and C2 (22 µF). Fit both capacitors. Nominal supply is 3.3 V. Use the E22 IPEX socket for the antenna. U2.21 is isolated from the header.

Fit two 1×11 male strips underneath. Remove the pin at J1.21 before soldering. Align pin 1 with J2.1 of the SX1262-Remote Rev. 0.3. Never insert or remove under power.

[Parts](BOM.csv) · [Pinout and mechanical checks](Integration.md) · [Bring-up on Sense Uno S3](../../../../docs/bringup/SX1262-Remote-Rev0.3.md)
