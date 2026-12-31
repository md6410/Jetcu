# Board V7: schematic

**Altium project, one sheet per module as on V6.1: [`hardware/v7/altium/JetcuV7.PrjPcb`](../hardware/v7/altium)**, see [below](#altium-files). KiCad 7 project: [`hardware/v7/kicad/jetcu_v7.kicad_pro`](../hardware/v7/kicad). To read without KiCad: [`hardware/v7/jetcu_v7.pdf`](../hardware/v7/jetcu_v7.pdf).
Parts list: [`hardware/v7/bom.csv`](../hardware/v7/bom.csv).

**Draft 9, reviewed for all conditions: [`BOARD_V7_REVIEW.md`](BOARD_V7_REVIEW.md). Only the switching of the bridges was simulated ([`RINGING_AND_PROTECTION.md`](RINGING_AND_PROTECTION.md)), nothing was built or measured.** Rules for the PCB: [`BOARD_V7_LAYOUT.md`](BOARD_V7_LAYOUT.md).
Close the open points below before ordering a board.

| Sheet | Content |
|---|---|
| battery | 28 V terminals, power monitor, main switch with soft start, feed of the auxiliary supplies |
| converter | Two phases with driver, inductor, current sensor, bus capacitors |
| starter, pump, separator | Driver, three half bridges, three shunts with amplifiers, three phase voltages |
| trip | 16 comparators and their limits |
| supply | 12 V, 5 V, 3.3 V, always-on 3.3 V, analog 3.3 V |
| mcu_power, mcu_io | RT1064. The signals come from [`pins.csv`](../hardware/v7/pins.csv) |
| analog | ADC for the slow signals, temperatures, thermocouple, pressures, motion sensor, memory |
| io | Fuel valve, igniter, CAN, aircraft connector |
| esp32 | ESP32-S3 with its own current limit, CAN transceiver and USB |

## How it is made and checked

`generate.py` writes the drawing. **Do not edit the `.kicad_sch` files by hand while the script is in use**, the next run overwrites them. Once the design moves to
Altium or is continued by hand in KiCad, the script is retired.

| Check | Result |
|---|---|
| `python3 tests/check_schematic.py`: netlist read by KiCad against the intended connections and `pins.csv` | 878 parts, 2478 pins, no difference |
| `python3 tests/check_altium.py`: netlist read from the Altium files against KiCad. The reader itself was checked with V6.1 (888 pads against its PCB) | 878 parts, 439 nets, no difference |
| Electrical rules check of KiCad 7.0.11, run in the program | Draft 7: 0 errors, 0 warnings. Not repeated since |
| The same check on damaged copies of the drawing (wires removed, signals exchanged) | 24 of 24 found |
| `python3 tests/check_margins.py`: limits recalculated from the values in the schematic, worst case | 0 problems |

They find wrong connections and wrong values of the limits. They do not find a wrong idea.

## Altium files

`hardware/v7/altium/generate_altium.py` cuts the KiCad drawing into modules and writes real Altium files. **They were not opened in Altium yet.** KiCad 7 reads all of them with its Altium import.

| Sheet | Modules on it |
|---|---|
| Main | All blocks, terminals, test points |
| PMU | ACS37800_CURRENT_SENS, MAIN_SWITCH, PRECHARGE, VAUX |
| BUCK28 | BUCK28_PHASE, twice |
| ESC_POWER (starter) | FD6288Q, Half-Bridge IPF067N20NM6 three times, supply sensor |
| ESC_NORMAL (pump and separator) | FD6288Q, Half-Bridge TPH1R306PL three times, supply sensor, fuses |
| SUPPLY | TPSM63603_12V, _5V, _3V3, LDO_SNVS |
| ANALOG | ADC_SLOW, CIT_RTD, EGT_THERMOCOUPLE, ICM-42688-P_IMU, BMP390L, EEprom |
| IO | MOSFET_PCH_SWITCH twice, CAN Driver |
| ESP32 | ESP32_SUPPLY, ESP32_USB, CAN Driver |
| TRIP, Mcu, Mcu_Power | |

First steps in Altium:

1. Open `JetcuV7.PrjPcb`, then Project > Validate. The hierarchy mode is automatic: ports connect to sheet entries, and GND, +3V3, +3V3A, +5V, +12V are the same everywhere.
2. Install the library of V6.1 (`M410-library.IntLib`). Parts that V6.1 has carry its footprint names. The others carry the KiCad name: draw or choose these footprints. The list is in [`bom.csv`](../hardware/v7/bom.csv).
3. Compare pad numbers with the symbol for LED, diodes, TPH1R306PL and SI7469DP. The two MOSFETs have several pads per pin, set as on V6.1.
4. A sheet that is used several times gives its parts a letter (`R416A`, `R416B`). So these designators differ from `bom.csv` and from [`BENCH_TEST.md`](BENCH_TEST.md), which use the KiCad numbers.
5. From the first change by hand on, do not run the script again: it overwrites the files.

## New parts, not on the earlier pages

| Part | Why |
|---|---|
| TPSM63603RDHR, 3 pieces | 12 V, 5 V and 3.3 V. The module of V6.1, here the adjustable version for all three |
| TMCS1123B1A, 3 pieces | Current in the plus supply of each bridge. Finds a motor wire that touches the engine |
| LM5060 | Drives the main switch, opens above 33.9 V without the processor |
| LMV339, 4 pieces | The 16 comparators |
| ADC128S102 | Slow signals. Replaces the multiplexer of the earlier drafts |
| TPS3823-33 | Reset at 2.93 V and by the watchdog. Replaces two chips of V6.1 |
| MAX31856 | Thermocouple with cold junction and broken wire detection |
| MAX31865 | Inlet air: low resistance sensor, two or three wires. 1 kΩ 0.1 % reference |
| AP2112K-3.3 | Clock domain of the processor |
| TPS2553 | Current limit for the supply of the ESP32 |
| ESD2CAN36, BAT54C, BAV70 | Protect the connector lines against 28 V and static discharge |

## Main switch and precharge

The first version charged the capacitors of the board (about 4 mF) through the main switch. The datasheet of the TPH1R306PL (Rev. 4.0.A, Fig. 8.16) does not allow it:

| | Current | Allowed at 25 °C |
|---|---|---|
| First version, 28 V across the switch, 0.12 s | 1.0 A | 0.33 A continuous, 0.55 A for 10 ms |
| Now, normal start, below 2 V across the switch | 0.44 A | 29 A continuous |
| Now, worst case: 32 V battery, bus only at 13.6 V | 0.44 A | 0.67 A continuous |

So the capacitors are now charged through two resistors, a SI7469DP and an SS110, parts that the board already uses. The LM5060 is only released by
the voltage on the 28 V bus, so the switch cannot close into a short or onto an empty bus, whatever the firmware does. Sequence:

1. `PRECHARGE` on. After about 1.5 s `V_28` is within 1 V of the battery.
2. If it is not there after 3 s, `PRECHARGE` off and report a short on the 28 V bus. The resistors must not stay on into a short.
3. `MAIN_SW_EN` on, then `PRECHARGE` off.

## Limits set by resistors

| Limit | Value |
|---|---|
| Starter, pump, separator phase current | 67 A, 33 A, 33 A |
| Starter, pump, separator supply current (phase to ground) | 131 A, 59 A, 59 A |
| Converter phase current, reverse current | 29 A, -5 A |
| 100 V bus, 28 V bus | 109 V, 33 V |
| Gate supply too low | 10.1 V |
| Main switch opens, may close | above 33.9 V, when the 28 V bus is above 13.6 V |

Two things the firmware has to know:

- The trip comparators see only current from the MOSFET into ground. Current in the other direction shows up in the other two phases, at a higher limit.
- Shorting the generator with the low sides trips `TRIP_ST`. The firmware must ignore that signal while it does so.

## Auxiliary supplies

An earlier draft used three LM5164 with 100 V input. The owner pointed out that everything runs from 28 V and that the module of V6.1 is good. Checked again: that is right.
The TPSM63603 has the inductor inside, delivers 3 A instead of 1 A and saves 10 parts. It works up to 36 V and survives 40 V. Calculated voltage at its input:

| Event | 28 V bus | Input of the modules |
|---|---|---|
| Battery plugged in, 0.5 to 5 µH of cable | | below 30 V |
| Converter MOSFET fails as a short at 80 V, battery disconnected | 41 V | 37.0 V |
| The same at 109 V | 47 V | 37.4 V |

This needs three small changes: 2.2 Ω and a SMDJ30A in front of the modules, SMDJ30A instead of SMDJ33A everywhere, and a limit of 33 V instead of 36 V for the 28 V bus.
On V6.1 the power good outputs have no pull-up (H12). Here they have.

**With the battery connected** the fault is much milder. The owner uses a lead acid battery, which takes the surplus current. Calculated for the same shorted MOSFET, with
15 to 60 mΩ of battery and cable: 31 to 35 V on the 28 V bus at 80 V, 33 to 39 V at 109 V. The resistor and the SMDJ30A are for the moments without the battery: loose terminal,
blown fuse, or the main switch open, which opens in exactly this fault.

## Open before a layout

1. ~~Processor pins~~: done, all agree with the reference manual of NXP.
2. **Footprints.** Missing: RT1064 (BGA, 0.8 mm), TPSM63603, AGP4233 inductors, ACT45B choke, BMP390L. Placeholders: fuses (V6.1 has 6125), the 4.7 µH inductor of the
   processor, TPH1R306PL and SI7469DP (PowerPAK SO-8). Take the footprints of V6.1, which were built and fit.
   The TPH1R306PL comes in two packages, SOP Advance and SOP Advance(N), with slightly different pads. The TPHR8504PL of V6.1 must be checked against the one that is bought.
3. **100 V ceramics.** 26 x 2.2 µF, 250 V. How much remains at 100 V has to be read in the datasheet of the part that is bought. At least 30 µF are needed.
4. **Precharge resistors.** 2 x 47 Ω, 2512. Each takes about 1 J in half a second. The part that is bought must allow this pulse.
5. **Fuel pressure sensor** is assumed (0 to 5 V).
   **Inlet air sensor** (owner: PT100, must get little current): 1 kΩ in series limits the current to less than 2 mA, and the firmware
   switches it on for 80 ms per second. A PT100 is the standard setting; others from 10 to 800 Ω need only new settings.
   It has two wires: connector pins 3 and 5, pin 4 stays empty, jumper JP1001 is closed on the bare board. For a sensor with three wires cut it. Wiring, limits and
   registers were compared with the MAX31865 datasheet (rev. 3): three-wire circuit, reference 350 Ω to 10 kΩ, inputs protected up to ±45 V. 10 kΩ between
   RTD_F and RTD_P keep the value right when the RTD_P wire breaks.
6. **Battery cable fuse.** About 60 A, outside the board.
7. **Starting through the converter.** The high sides need a 2 µs low side pulse about every millisecond. To be proven on the converter test board.
