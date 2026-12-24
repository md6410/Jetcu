# Program for board V7

The complete program for the RT1064: [ECU program](../../app/README.md), [libraries](../../lib/README.md) and what is special
for this board. No vendor files, no operating system.

> **Not tried on a real board.** It runs on a [simulated board](../../../tests/board): start, supply, sensors, settings, serial,
> CAN, all three ways to measure a motor, and restart after a crash. The simulation is only as good as our reading of the data
> sheets. Order for the first power-up: see below.

```sh
make                                   # build/jetcu_v7.elf, .hex and .bin; needs gcc-arm-none-eabi
RENODE=/path/renode ../../../tests/run_board_tests.sh
```

| File | What it does |
|---|---|
| `main.c` | Order of everything: every 10 ms the ECU step, in between messages, vibration, saving |
| `power.c` | Capacitors through resistors, main switch, 12 V of the gate drivers. Three tries, then it stays off |
| `motors.c` | Starter, pump and separator on the PWM units; FOC or ESC as fitted |
| `sensors.c` | All sensors. One that is missing is told to the station, the rest works on |
| `board_pins.h` | Made by `make_pins.py` out of [`pins.csv`](../../../hardware/v7/pins.csv) |

## What works and what does not

- **The engine cannot be started yet.** The voltage converter has no program (`CONVERTER_WORKS` in `board.h`), its MOSFETs stay
  off. The starter then gets its current through their body diodes, so it is limited to 10 A. START is refused with a text.
- Single parts can be tried from the station: pump, separator, igniter, valve, measuring the motors.
- **Engine speed** comes from the voltages of the starter: right from about 1 V per phase on. Below that it shows 0.
- **FOC or ESC** for pump and separator: fit the resistors, then choose the same in the settings (`pump.mode`, `separator.mode`).
  If the two do not agree, the motor does not run. The starter can do both without any change.

## If something goes wrong

| What | Then |
|---|---|
| Trip of a comparator | The PWM unit switches off by itself, without the program |
| Motor interrupt missing for 3 ms, main program for 100 ms, or a fault | Everything off, restart, text in the station |
| Even that does not work | Watchdog restarts after 0.5 s |
| Supply of the gate drivers or main switch fails | Motors off, valve closed |

## First power-up

1. Only 3.3 V from a bench supply, 28 V terminals open, no motors. Load the program over SWD. The LED blinks once a second.
2. The ESP32-S3 with the web station at its connector: all sensors without an error text?
3. 28 V from a bench supply with **2 A limit**, no motors. The station has to show the battery voltage and no power error.
4. A small motor at the pump output, limit 5 A: measure it from the station, then turn it slowly.
5. Starter and converter only after the converter has its program.
