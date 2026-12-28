# Decisions and open questions

One page with what was decided and why, and what nobody knows yet. When a decision changes, change it here too.
"Owner" means that the owner of the project said so, not that it was measured.

## Order of work

1. Present board V6.1: pump and separator, then communication, then the starter. [`BOARD_V61_BRINGUP.md`](BOARD_V61_BRINGUP.md)
2. Then board V7, with what was learned. [`BOARD_V7_SCHEMATIC.md`](BOARD_V7_SCHEMATIC.md)

The owner draws the PCB of V7 in Altium. The KiCad files are the schematic only.
The old V6.1 firmware in `firmware/Keil/` stays as it is unless the owner approves a change. Faults in it are listed in [`REVIEW.md`](REVIEW.md).

## Decided

| What | Decision | From |
|---|---|---|
| Processor | One RT1064 controls all motors and the converter. No motor or converter controller chips | Owner |
| Station | ESP32-S3 module with the web page, by serial, CAN as the second way | Owner |
| Library | Everything in `firmware/lib/` must be usable in other projects: up to 4 motors, FOC or ESC, least CPU time and heat | Owner |
| Generator | 80 V at most in normal use, the input must stand 100 V | Owner |
| 28 V side | All consumers are on the 28 V bus. The battery is lead acid and stays connected, but losing it must not burn anything | Owner |
| Output, starter | 30 A at 28 V plus the pumps. The starter never needs more than 40 A | Owner |
| MOSFETs of starter and converter, V7 | IPT067N20NM6, 200 V, TOLL, ten of them. [Why](BOARD_V7_POWER.md#mosfets) | Owner, because the IPF067N20NM6 was hard to buy |
| The same places on V6.1 | Keep IPB044N15N5 until a generator turns | Calculated |
| MOSFETs of pump and separator | TPH1R306PL, 60 V | Owner |
| Current measurement, V7 | Three shunts per motor | Owner |
| Current measurement, V6.1 | The one shunt that is there. Enough for FOC, simulated | From the netlist |
| FOC or ESC on V7 | Chosen by resistors for pump and separator, so that no multiplexer is needed. The starter can do both | Owner |
| FOC or ESC on V6.1 | Chosen by a setting | From the netlist |
| Generator as rectifier | The starter's MOSFETs switch on together with their diodes. `power.rectifier` = 0 turns it off | Calculated and simulated |
| Exhaust temperature | Thermocouple. Type K is assumed | Owner |
| Inlet temperature | PT100, two wires, little current so that it does not heat itself | Owner |
| 10 V at the connector | Only feeds the knob for starting by hand, nothing else | Owner |
| Aircraft connector | Goes to the autopilot. The CAN messages of the TJ100 are those of the V6.1 program | Owner |

## Open questions

| What | Needed for | How to find out |
|---|---|---|
| Data of the motors of pump, separator and starter | Everything that turns | "Identify the motors" on the page, pole pairs by hand |
| Which changes are already made on the V6.1 board (D21, D3, capacitors, C71/C72, C24/C106) | More than 20 V | Look at the board |
| Real values of R128, R144, R148 and the size of the EEPROM on V6.1 | Inlet temperature, saving the settings | Read the parts |
| Are the signals of fuel valve and igniter really swapped (H6)? | Before any fuel | Meter, no fuel |
| Generator: voltage without load (must stay below 160 V) and short-circuit current | V7, converter | Measure |
| Type of the fuel pressure sensor. 0 to 5 V is assumed | V7 | Data sheet |
| Type of the thermocouple. K is assumed | Exhaust temperature | Colour or label of its cable |
| What pin 1 of the aircraft connector does. Taken as a switch to ground | Starting by the switch | Wiring of the aircraft |
| TJ100 register 45 ("Yr") and the bits in 70 and 71 | Same behaviour as the factory ECU | A log from a factory ECU |
| Do the Keil projects build in µVision itself? Only tried with clang | Loading with Keil | First build, "Build Output" window |
| Wi-Fi, range and heat of the ESP32-S3 | Station | A real module, not at hand yet |
| Licences for code and hardware, and the old archives | Open source | See [`ROADMAP.md`](ROADMAP.md#before-it-is-announced-as-open-source) |

Nothing of the new software has run on a real board yet.
