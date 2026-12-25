# Program for board V6.1

A new program for the board that exists: fuel and oil pump, separator, sensors, station, CAN. It shares nearly everything with
[board V7](../v7/README.md). The old Keil project in `firmware/Keil/` is not touched, but loading this program **replaces** the old one on the board.

> **Not tried on a real board.** It runs on a [simulated board](../../../tests/board), and its pins are compared with the netlist of the PCB.
> Steps and changes on the board: [`docs/BOARD_V61_BRINGUP.md`](../../../docs/BOARD_V61_BRINGUP.md).

```sh
make                                   # needs gcc-arm-none-eabi and python3
RENODE=/path/renode ../../../tests/run_board_tests.sh v61
```

With Keil: `keil/jetcu_v61.uvprojx`. Once per board the target `Loader`, then `Jetcu V6.1`. Everything else as [for V7](../v7/README.md#with-keil).

| File | What it does |
|---|---|
| `motors.c` | Pump and separator with one shunt each. FOC or ESC by a setting, no resistor has to be moved |
| `supply.c` | The 10 V of all gate drivers: on above 11.5 V, off below 9.5 V. The settings that differ from V7 |
| `sensors.c` | Current of the board, exhaust, inlet, knob, acceleration |
| `board_pins.h` | Made out of [`pins.csv`](../../../hardware/v61/pins.csv) by `../common/make_pins.py v61` |
| [`../common/`](../common) | For all boards: `main.c`, the update, the Makefile, the tools for Keil |

## What works and what does not

- **Pump and separator:** FOC and ESC, measuring the motor, both at the same time. 25 kHz, the same for both.
  ESC only up to 12500 rpm with 4 pole pairs, FOC is not limited by this.
- **Current:** the amplifiers end at 16.5 A. The settings begin with 12 A, and the motor goes off at 15 A.
- **The starter and the converter always stay off.** Their pins are held low. So the engine cannot be started, and the page says why. The starter is
  [step 8](../../../docs/BOARD_V61_BRINGUP.md#order).
- **No protection in hardware.** Only the program notices too much current, within one or two PWM periods (40 to 80 µs). Always a supply with a current limit.
- **Engine speed:** not measured. When the program sees voltage at the starter, it takes the engine as turning and refuses all tests.
- **Exhaust temperature:** up to about 960 °C, there the amplifier ends. An open wire is noticed. The wires end on the board, whose temperature is measured by the ICM-42688.
- **Inlet temperature:** nothing at present. The gain is 285 (R144 284 kΩ), so the signal is always at its end. With **R144 = 20 kΩ** it works, the program is made for that.
- **Settings** need an EEPROM of 32 kB (AT24C256) or more. The list of parts says only "AT24C**". If it is smaller, the page says so and nothing is saved.
- **Supply voltage** comes from the divider at the bus, not from the ACS37800: the value of its resistor R128 is not in the files.
- **Fuel valve and igniter:** their two signals are swapped between the schematic of the processor and of the outputs (H6). The program follows the tracks: valve `C7`, igniter `A7`.
  Check it with a meter before there is any fuel.
