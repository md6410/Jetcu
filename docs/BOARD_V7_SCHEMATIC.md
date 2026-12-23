# Board V7: schematic

KiCad 7 project: [`hardware/v7/kicad/jetcu_v7.kicad_pro`](../hardware/v7/kicad). To read without KiCad: [`hardware/v7/jetcu_v7.pdf`](../hardware/v7/jetcu_v7.pdf).
Parts list: [`hardware/v7/bom.csv`](../hardware/v7/bom.csv).

**A first draft. Nothing of it was simulated, built or measured.** Do not order a board from it before the open points below are closed.

| Sheet | Content |
|---|---|
| battery | 28 V terminals, power monitor, main switch with soft start, feed of the auxiliary supplies |
| converter | Two phases with driver, inductor, current sensor, bus capacitors |
| starter, pump, separator | Driver, three half bridges, three shunts with amplifiers |
| trip | 16 comparators and their limits |
| supply | 12 V, 5 V, 3.3 V, always-on 3.3 V, analog 3.3 V |
| mcu_power, mcu_io | RT1064. The signals come from [`pins.csv`](../hardware/v7/pins.csv) |
| analog | Temperatures, thermocouple, pressures, motion sensor, memory |
| io | Fuel valve, igniter, CAN, aircraft connector |
| esp32 | ESP32-S3 with its own supply, CAN transceiver and USB |

## How it is made and checked

`generate.py` writes the drawing. **Do not edit the `.kicad_sch` files by hand while the script is in use**, the next run overwrites them. Once the design moves to
Altium or is continued by hand in KiCad, the script is retired.

| Check | Result |
|---|---|
| `python3 tests/check_schematic.py`: netlist read by KiCad against the intended connections and `pins.csv` | 706 parts, 1979 pins, no difference |
| Electrical rules check of KiCad 7.0.11, run in the program | 0 errors, 0 warnings |
| The same check on damaged copies of the drawing (wires removed, signals exchanged) | 24 of 24 found |

These checks find wrong and missing connections. They do not find a wrong value or a wrong idea.

## New parts, not on the earlier pages

| Part | Why |
|---|---|
| LM5164, 3 pieces | 100 V supplies for 12 V, 5 V and 3.3 V, one type and one inductor. V6.1 used parts for 36 V |
| LM5060 | Drives the main switch, limits the inrush current, opens above 36.3 V without the processor |
| LMV339, 4 pieces | The 16 comparators |
| TPS3823-33 | Reset at 2.93 V and by the watchdog. Replaces two chips of V6.1 |
| MAX31856 | Thermocouple with cold junction and broken wire detection |
| AP2112K-3.3, 2 pieces | Clock domain of the processor, and a separate supply for the ESP32 |

## Limits set by resistors

| Limit | Value |
|---|---|
| Starter, pump, separator phase current | 70 A, 38 A, 38 A |
| Converter phase current, reverse current | 30 A, -5 A |
| 100 V bus, 28 V bus | 109 V, 36 V |
| Gate supply too low | 10.1 V |
| Main switch opens, may close | above 36.3 V, from 13.6 V |

Two things the firmware has to know:

- The trip comparators see only current from the MOSFET into ground. Current in the other direction shows up in the other two phases, at a higher limit.
- Shorting the generator with the low sides trips `TRIP_ST`. The firmware must ignore that signal while it does so.

## Open before a layout

1. **Processor pins.** Compare the ADC channel numbers with the reference manual.
2. **Footprints.** Missing: RT1064 (BGA, 0.8 mm), AGP4233 inductors, ACT45B choke, BMP390L. Placeholders: fuses (V6.1 has 6125), the 4.7 µH inductor of the
   processor, TPH1R306PL and SI7469DP (PowerPAK SO-8). Take the footprints of V6.1, which were built and fit.
3. **100 V ceramics.** 26 x 2.2 µF, 250 V. How much remains at 100 V has to be read in the datasheet of the part that is bought. At least 30 µF are needed.
4. **Main switch at power-up.** The MOSFETs carry about 0.9 A at up to 28 V for 0.12 s while the capacitors charge. Check this in the safe operating area of the TPH1R306PL,
   whose datasheet could not be opened.
5. **Inlet temperature and fuel pressure sensors** are assumed (10 kΩ NTC, 0 to 5 V). The real sensors of the engine are not known.
6. **Battery cable fuse.** About 60 A, outside the board.
7. **Starting through the converter.** The high sides need a 2 µs low side pulse about every millisecond. To be proven on the converter test board.
