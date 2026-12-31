# Board V7: rules for the PCB

For the owner, who draws the board. Schematic: [`hardware/v7/jetcu_v7.pdf`](../hardware/v7/jetcu_v7.pdf). Parts and what to buy: [`hardware/v7/bom.csv`](../hardware/v7/bom.csv).
The numbers are engineering estimates, not measured on a board.

**Into Altium:** open [`hardware/v7/altium/JetcuV7.PrjPcb`](../hardware/v7/altium), see [`BOARD_V7_SCHEMATIC.md`](BOARD_V7_SCHEMATIC.md#altium-files). Afterwards compare the number of parts (878) and nets
(439) with [`intended_nets.csv`](../hardware/v7/kicad/intended_nets.csv). Take the footprints from V6.1 wherever the part is the same, they are proven.

## Before placing

| Footprint | State |
|---|---|
| IPF067N20NM6, D2PAK with 7 pins | From V6.1, that of the IPB044N15N5: gate 1, drain 4 and tab, source 2, 3, 5, 6, 7 |
| RT1064, TPSM63603, ACT45B, fuses 6125, inductor VLCF5028, ICM-42688-P | From V6.1 |
| Inductors AGP4233-223ME, BMP390L | New, draw from the datasheets of Coilcraft and Bosch |
| TPH1R306PL | Two packages exist, SOP Advance and SOP Advance(N). Draw for the one you buy |
| TMCS1123, SOIC-10 DVG | New, draw from the datasheet of TI (DVG0010A). Two wide pads for 40 A |
| UCC21540 (SOIC-16 wide), LM5060, TPS2553, LMV339, ESD2CAN36 | Standard packages, check against the datasheets |

## Layers and copper

- At least 6 layers. Suggested: 1 power and parts, 2 solid ground, 3 signals, 4 supplies, 5 solid ground, 6 power and signals. 70 µm copper outside, 35 µm or more inside.
- **One solid ground, not cut.** Separate the currents by placement: power on one side, processor and sensors on the other. Do not split analog and power ground.
- Thickness 1.6 mm or more. Fix the heavy inductors and capacitors mechanically or with glue, because of vibration.

## Placement

```
 28 V terminals, main switch | converter | 100 V capacitors | starter bridge, starter terminals
 ----------------------------------------------------------------------------------------------
 pump bridge | separator bridge | 12 V, 5 V, 3.3 V | processor, sensors | ESP32 at the edge, connectors
```

All parts with a large loss (IPF067N20NM6, TPH1R306PL, inductors, 2512 shunts) belong on the side that touches the housing.

## Current and distance

| Net | Current | Copper | Distance to other nets |
|---|---|---|---|
| VBUS, ST_U/V/W | 40 A | Areas on two layers or more, 20 mm wide | 1.5 mm outside, 0.6 mm inside |
| BK1_SW, BK2_SW | 26 A peak | **As small as possible**, only MOSFETs, inductor and driver | 1.5 mm |
| BKx_HG, BKx_VB, STx_HG, STx_VB | 2 A pulses | 1 mm, short | 1.5 mm |
| V28, VBAT, VBAT_SW, SW_MID | 40 A and pumps | Areas on two layers or more, 20 mm wide | 0.5 mm |
| ST_VP (between sensor and starter bridge) | 40 A | As VBUS | As VBUS |
| FP_VM, SP_VM, FP_VP, SP_VP, pump phases | 20 A | Area, 10 mm wide | 0.5 mm |
| VAUX, +12V, +5V, +3V3 | 1 A | 1 mm or area | 0.2 mm |
| Signals | | 0.15 mm | 0.15 mm |

- About 1 A per 0.3 mm via. A change of layer at 40 A needs 40 vias or more.
- 1.5 mm at 100 V is for a coated board. Coat it anyway, against moisture.

## The rules that decide whether MOSFETs survive

1. **Ceramics directly at each half bridge.** The loop ceramic, high side, low side, (shunt), ground, ceramic must be as small as possible: aim for 10 nH. Ground on layer 2 directly below.
   Ten of the 2.2 µF at each converter phase, two at each starter phase, two 10 µF at each pump phase.
2. **Driver within 20 mm of its MOSFETs.** Gate line and its return (source) next to each other or on top of each other. Never under the switching node of another phase.
3. **Return of the high side driver** (BKx_SW, ST_x, FP_x, SP_x at the driver) directly from the source pad of the high side MOSFET, not from the inductor or the motor terminal.
   **At the IPF067N20NM6 from pin 2 alone:** no copper area on it, only the line to the driver and the 47 kΩ. The load current uses pins 3, 5, 6 and 7. A net tie keeps the two apart
   in the program, as `NT2` on V6.1. The same for the low sides of the converter, back to pin VSSB of the driver. The low sides of the starter have a shunt below them: there pin 2 is connected with the others.
   **Supply sensor TMCS1123:** between the bulk capacitors and the ceramics of its bridge, so all ceramics of the bridge are behind it and the fast loop stays short. No copper of VBUS may bypass it.
   Keep 1.5 mm between its two power pads and the signal side, and no 40 A copper under or beside its body. Its 100 nF directly at pin 8.
4. **Bootstrap capacitor at the pins** VB and VS, 12 V ceramics at the pins of the driver.
5. **Damping** directly from switching node to ground, at the low side MOSFET, with the shortest possible loop: converter 4.7 Ω and 2.2 nF, pump and separator 2.2 Ω and 4.7 nF, starter only the places.
   The 4.7 Ω of the converter makes up to 1.9 W: copper area on it, no electrolytic capacitor beside it.
6. **TVS** close to the terminals, with short wide connections. SMDJ120A at the converter MOSFETs. The one of VAUX at the inputs of the three modules.
7. The five 470 µF between converter and pump fuses. The 100 V capacitors between starter bridge and converter.

## Current measurement

- Four-wire connection: two lines from the **inner** edges of the shunt pads, next to each other, to the two 10 Ω. No other current in them.
- 10 Ω, capacitor and amplifier close together. The amplifier may sit 20 to 30 mm away from the shunt, not below a switching node.
- `100 Ω, 1 nF` at the output: place the 1 nF at the processor, not at the amplifier.
- The ground side of the shunts of one motor must meet in one wide area.
- Comparators near the processor, 100 nF of the limits at their inputs.

## Phase voltages

- The upper resistor (33 kΩ, 49.9 kΩ) at the bridge. Then the line carries only a few volts.
- The 2.2 kΩ and the 100 pF at the processor.
- The two 0 Ω places of a phase directly side by side, close to the ball, with one pad in common if possible: no open stub on the line, and only one can be fitted.
- The three 1 kΩ of `FP_ISUM` and `SP_ISUM` at the amplifiers, the 1 nF at the processor.
- ADC128S102 near the processor on the quiet side, 1 µF and 100 nF within 10 mm.

## Supplies and processor

- TPSM63603: layout as in its datasheet, input ceramics on both sides of the module, many vias below the ground pads. It cools through the board.
- Take three separate branches from the output of the 3.3 V module: processor, ferrite of +3V3A, ESP32.
- RT1064: one small ceramic at every supply ball group from the other side. The 4.7 µH and its capacitors within 10 mm. Crystals within 5 mm, ground below, no other line there.
- MAX31856 and its connector away from anything warm: its cold junction is measured in the chip. Also away from the 12 V module.
- MAX31865: the 1 kΩ reference and the 100 nF across the sensor directly at the chip. RTD_F, RTD_P and RTD_N side by side to the connector.
- ICM-42688-P in a calm corner near a mounting hole. Not next to inductors.
- BMP390L away from heat. The housing needs a small hole.

## Heat

- Thermal vias 0.3 mm, distance 1 mm, below every D2PAK and SOP Advance MOSFET, filled if possible (otherwise the solder flows away).
- D2PAK MOSFETs: 25 vias or more each, connected to a copper area on the housing side. Insulating thermal pad of 0.5 to 1 mm to the housing: it must withstand 200 V or more.
- NTC resistors directly beside the hottest MOSFET (converter high side, starter low side, pump), connected to the same copper only through ground.
- Shunts, precharge resistors and 2.2 Ω get warm: no electrolytic capacitor beside them.

## Outside and connectors

- **ESP32:** antenna over the board edge, no copper on any layer within 15 mm around it. A metal housing blocks the radio: a plastic window, or the WROOM-1U version with a cable.
- ESD2CAN36, USBLC6 and the resistors of the connector lines directly at the connector, with a via to ground at the pin.
- Pairs CANH/CANL and USB D+/D- side by side. USB 90 Ω.
- Different sizes or shapes for + and - of the battery, so they cannot be exchanged.
- Mounting holes insulated from ground, except one. The engine is a second ground path otherwise.
- Print names and polarity at all terminals. Print "100 V, wait 2 minutes" next to the 100 V capacitors.
- Test points: 19 are in the schematic. Add short ground loops near both bridges for the oscilloscope.

## For the first tests

- **Two pads VBUS and GND, 4 mm holes or M3,** next to the 100 V capacitors. The converter is tried with a laboratory supply before any generator is connected, and there is no
  other place for that wire. `TP705` is only for measuring. Not in the schematic, no part needed.
- `R609`, `R611`, `R613`, `R614` and `R617` within reach of a soldering iron: the limits are lowered there for the first turns of the motors.
- Fuses F401 to F403 and F501 to F503 easy to take out.

The order of the tests is in [`BENCH_TEST.md`](BENCH_TEST.md).
