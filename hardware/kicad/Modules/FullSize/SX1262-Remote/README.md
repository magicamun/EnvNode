# EnvNode FullSize SX1262 Remote Radio Module

This KiCad 10 project implements a Revision 0.3.1 EnvNode FullSize radio daughterboard using the complete EBYTE E22-900M22S module. The E22 contains a Semtech SX1262 transceiver and supports the 868 MHz and 915 MHz ISM bands. The regional frequency and radio parameters are selected in firmware.

The board uses the 38 mm × 64 mm FullSize outline, bottom-mounted 2 × 7 THT module connector, two M2.5 support holes and the standard module-identification EEPROM circuit.

For supported operation, the module-identification EEPROM and its decoupling capacitor must be populated, and the EEPROM must contain a valid descriptor matching SX1262-Remote. Operation without module identification is not supported; the manual fallback described for DuoRelay and AnalogHydroPressure does not apply. This is a module requirement, not a statement that automatic radio-driver activation is already implemented.

See the [Sense Uno S3 integration and release checks](Integration.md) and [InvenTree BOM worksheet](BOM.csv).

[Bring-up und Prüfprotokoll für Sense Uno S3](../../../../../docs/bringup/SX1262-Remote-Rev0.3.md)

## Assembly

Revision 0.3.1 moves the identification EEPROM U3 and its bypass capacitor
C4 to the front. The [manufacturing record](production/Manufacturing.md)
describes the nine top-side placements. Use the CSV files in production
for JLCPCB. The root BOM.csv covers the kit, including customer assembly.
C2 on this board remains optional and has no paste apertures. The separate
carrier retains both of its capacitors.

Fit J1 underneath and J2 on top. Use two 1×11 female strips for J2 and block position 21 marked 21 KEY. Secure the FullSize board before inserting the [E22-Carrier Rev. 0.2](../../../Adapter/EBYTE%20E22-Carrier/README.md). Match the pin 1 marks and remove all power before mating.

InvenTree assembly ENK-00068 still references ENP-00217 for PCB 0.3. Confirm the PCB assignment for 0.3.1 before release. The BOM counts two individual 1×11 sockets at J2, five contact pairs at JDBG1 and three positions at JRF1. The carrier is a separate subassembly (ENK-00067). Its U2, C1 and C2 must be counted only once. JDBG1 and JRF1 may remain bare test pads.

## Host interface

The E22 is connected to the EnvNode host as follows:

| E22 signal | EnvNode signal | Function |
| --- | --- | --- |
| MOSI | SPI_MOSI | SPI data from host |
| MISO | SPI_MISO | SPI data to host |
| SCK | SPI_SCK | SPI clock |
| NSS | SPI_CS | Active-low SPI chip select |
| DIO1 | AUX_GPIO1 | Configurable radio interrupt |
| BUSY | AUX_GPIO2 | Radio busy indication |
| NRST | PCA9536 IO0 | Active-low hardware reset |

The PCA9536 GPIO expander is connected to I2C0. I2C1 remains unused by the radio circuitry. NRST and SPI_CS each have an external 10 kΩ pull-up to +3V3_SYS.

## RF-switch control

E22 DIO2 is connected directly to TXEN and must be enabled as the SX1262 RF-switch control output in firmware (`SetDIO2AsRfSwitchCtrl`). A BC817 NPN inverter generates the complementary RXEN signal:

- DIO2/TXEN high: TXEN high, RXEN low, transmit path enabled.
- DIO2/TXEN low: TXEN low, RXEN high, receive path enabled.

The inverter uses a 1 kΩ base resistor and a 10 kΩ RXEN pull-up. This hardware interlock avoids timing-dependent RF-switch control through an I2C GPIO expander.

## Power supply

Supply both boards from +3V3_SYS. On the FullSize board C1 has been removed, C2 (22 µF) is optional and marked DNP, and C3/C4 (100 nF) are required. On the carrier both C1 and C2 are required.

## Antenna options

Connect a suitable antenna to the E22 IPEX socket before transmitting. J2.21 is reserved for keying. JRF1 carries logic signals only.

See the [module interface specification](../../../../../docs/EnvNode_Module_Interface_Hardware_Specification.md).
