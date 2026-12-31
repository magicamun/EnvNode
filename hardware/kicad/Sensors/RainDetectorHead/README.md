# EnvNode RainDetector Head — Revision 0.2

## Current mechanical revision - 2026-10-21

PCB **ENP-00139**, revision **0.2**, paired with RainDetectorController **0.4**.
The outline is **62.12 x 54.52 mm** (Edge.Cuts centerline), enlarged for the
housing seal; mounting holes moved with the outline. The active C1 detector
geometry, J1/J2 positions/orientations and PCB pad-net assignments are unchanged
relative to the previous committed PCB. No electrical or firmware change follows
from this mechanical revision. The head C1 footprint identifier is
`RainDetector_Interdigitated_44.78x37.25mm_P0.51mm`.

![Current component/sensor side](../../../../images/rain-detector/RainDetectorHead-Rev0.2-top.png)

![Current underside](../../../../images/rain-detector/RainDetectorHead-Rev0.2-bottom.png)

Current guide: [Revision 0.2 assembly and bring-up](Documentation/RainDetectorHead_Bestueckungs_und_Bringup_Rev0.2.pdf).
Structure, typography, ochre colors and component-table columns follow the
DuoRelay revision 0.3 assembly guide.
Native KiCad renders and source fingerprints: [render provenance](../../../../images/rain-detector/README.md).
## Assembly options for ENK-00030

The customer fits all components in the self-solder kit. For pre-assembly,
select **bottom only** and exclude DNP in the fabrication toolkit.

| Reference | IPN | Quantity | Assembly |
| --- | --- | ---: | --- |
| R1–R20 | ENP-00115 | 20 | Bottom SMT, Yageo RC1206FR-0715RL (C137386), 15 Ω ±1%, 250 mW per resistor |
| J1, J2 | ENP-00111 | 1 strip | Customer cuts two 2×2 headers from the 2×10 strip and solders them on the bottom before mating. |

C1 is the interdigitated electrode on ENP-00139. Keep it out of the BOM
and placement file. The top has no paste. J1 and J2 omit B.Paste locally,
which causes two library footprint warnings. After library updates, verify
40 paste apertures on the bottom, all on the heater resistors.

Physical qualification remains pending. Earlier PDFs retain their original scope.

## Previous revision notes (historical)


Passive capacitive sensor head with two soldermask-covered interdigitated
F.Cu electrodes and twenty 15-ohm 1206 heater resistors on B.Cu.
The five parallel strings of four resistors give 12 ohms, approximately
417 mA and 2.08 W at 5 V (0.104 W per resistor). Select resistors rated at
least 0.25 W and check their temperature derating.

The controller and head are separate fabrication projects with independent
revisions. This head is paired with RainDetectorController revision 0.3.
The old `../Raindetector/` project is the earlier Stall.biz adapter prototype.

## Interface

| Head contact | Function | Controller contact, nominal assembly |
|---|---|---|
| J1.1 | HEATER+ | J1.1 |
| J1.4 | GND / electrode 2 | J1.4 |
| J2.1 | SENSE / electrode 1 | J2.1 |
| J2.4 | HEATER- | J2.4 |
| J1/J2 pins 2 and 3 | Unconnected, mechanical support | Unconnected |

Both boards face B.Cu toward each other. The SMD header contact axes, not
its alternating solder-pad centers, determine the mating positions.
The current connectors are 2x2 SMD headers. The table lists electrical
assignments from the current PCB, not a mechanical mating qualification.
Verify contact alignment and orientation with the selected sockets before assembly.
Confirm the actual header/socket mating height from the selected parts.

## Sensor and fabrication

C1 represents manufactured copper, not a component to purchase or solder.
The project-local footprint table resolves the sensor footprint from
`../../Libraries/EnvNode-Footprints.pretty`.
The custom design rule permits 0.10 mm clearance only between objects of C1;
other copper keeps its normal clearance requirements.

The sensor pads have no F.Mask or F.Paste openings. The current two vias
are front-plugged and front-tented (Type IV-a intent), NOT filled and capped:
`capping` and `filling` are disabled. Confirm the plugging process and
water exclusion with the fabricator; mask tenting alone is not a seal guarantee.
Any change to Type VII needs explicit fabrication settings and ordering notes.
The nominal 37.25 mm sensor height excludes the connection lobes; including
those, the copper height is about 40.27 mm.

Four 3.2 mm non-plated mounting holes are provided. Confirm screw/washer
clearance, mounting insulation and assembled spacing before manufacture.

## Validation

See `../RainDetectorController/README.md` for the shared validation commands.
ERC/DRC are design checks, not hardware or environmental qualification.
The assembled coated head has not yet been manufactured or tested.

Documentation correction, 2026-10-05: J2.1 is SENSE and J2.4 is HEATER- in the current PCB; the previous table described the earlier connector arrangement. The current outline is 62.12 x 44.12 mm. Historical 2026-09-14 checks predate the connector/outline changes committed on 2026-09-15.

## Assembly guide — 2026-10-06

`Documentation/RainDetectorHead_Bestueckungs_und_Bringup_Rev0.1.pdf` documents the current 62.12 x 44.12 mm board, 2x2 SMD headers, heater assembly, controller contact mapping, fabrication requirements, and separate heater/sensor checks. It includes current source hashes and PCB views using the common ORing camera angles.

The exported schematic netlist and PCB pad nets match. The heater was verified as five parallel strings of four 15-ohm resistors (R1-R4, R5-R8, R9-R12, R13-R16, R17-R20). No new full ERC/DRC or physical testing was performed for this documentation update.

Assembly table update, 2026-10-17: PDF page 2 now lists kit ENK-00005 and the
EnvNode article numbers, quantities and packages from `inventory/assemblies.rain.draft.json`
and `inventory/parts-preview.json`. ENP-00111 is one complete 2x10 strip for two
2x2 cut pieces. C1, mounting holes and separately required mounting hardware are
distinguished from purchased kit components. Other PDF pages remain unchanged.
