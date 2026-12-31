# EnvNode FullSize THT Module Template

This KiCad project is the 38 mm × 64 mm starting point for a FullSize daughterboard using module interface 0.3 with a bottom-mounted THT module connector.

PCB revision **0.3.1** moves the identification EEPROM (U2) and its 100 nF bypass capacitor (C1) to the front for single-sided SMT assembly. The revised routing leaves more room for connections at J1. Both parts remain DNP in the template. The connector pinout and mounting geometry are unchanged.

Copy the complete directory when starting a module. Do not add application circuitry to the template itself. Preserve the 2 × 7 connector mapping, connector axis 6.35 mm from the top edge, 2.7 mm M2.5 support holes at 27 mm and 59 mm, and the reference module-identification EEPROM circuit.

See the [module-interface hardware specification](../../../../../docs/EnvNode_Module_Interface_Hardware_Specification.md) and rerun ERC and DRC on every derived board.
