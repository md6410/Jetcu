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
| `converter.c` | The converter: battery to starter, generator to battery, shorted generator |
| `sensors.c` | All sensors. One that is missing is told to the station, the rest works on |
| `board_pins.h` | Made by `make_pins.py` out of [`pins.csv`](../../../hardware/v7/pins.csv) |

## What works and what does not

- **All parts of a start are there now, but only tried on the simulated board**: cranking through the converter, charging, a lost battery,
  a generator voltage that is too high. The program does not run on a real board before the steps below are done.
- **Converter:** 25 A to the 28 V side (`power.out_i_max`, up to 40 A). Less from 95 °C on, off at 110 °C. PWM of the motors: 20 or 40 kHz only,
  other frequencies are refused, because converter and motors would measure at the same time.
- **Too much generator voltage:** above 105 V the converter goes off and the starter's low sides short the generator until the engine has
  nearly stopped. This needs the 12 V of the gate drivers, so it does not work without a battery.
- **Generator current:** the MOSFETs of the starter bridge switch on together with their body diodes, above about 6 A. In the simulation the bridge
  then makes 3.6 W in place of 16 W at 25 A output. `power.rectifier` = 0 leaves it to the diodes alone, for comparing on the bench.
- Single parts can be tried from the station: pump, separator, igniter, valve, measuring the motors.
- **Engine speed** comes from the voltages of the starter: right from about 1 V per phase on. Below that it shows 0.
- **FOC or ESC** for pump and separator: fit the resistors, then choose the same in the settings (`pump.mode`, `separator.mode`).
  If the two do not agree, the motor does not run. The starter can do both without any change.

## If something goes wrong

| What | Then |
|---|---|
| Trip of a comparator | The PWM unit switches off by itself, without the program. A trip line that is not connected counts as a trip |
| Battery lost | The converter goes on alone and holds 28 V |
| Converter fault | Off, text in the station. The engine runs on from the battery. A new try with the next command, but not with a broken MOSFET |
| Motor interrupt missing for 3 ms, main program for 100 ms, or a fault | Everything off, restart, text in the station |
| Even that does not work | Watchdog restarts after 0.5 s |
| Supply of the gate drivers or main switch fails | Motors off, valve closed |

## First power-up

1. Only 3.3 V from a bench supply, 28 V terminals open, no motors. Load the program over SWD. The LED blinks once a second.
2. The ESP32-S3 with the web station at its connector: all sensors without an error text?
3. 28 V from a bench supply with **2 A limit**, no motors. The station has to show the battery voltage and no power error.
4. A small motor at the pump output, limit 5 A: measure it from the station, then turn it slowly.
5. Converter without generator: 28 V with a **5 A limit**, starter not connected. Dry crank from the station: the 100 V side has to follow the 28 V side.
6. A lab supply of 45 to 80 V, 2 A limit, in place of the generator, first with a battery and a small load. Then with a resistor as load: disconnect the battery
   and look at both sides with an oscilloscope. Raise the current step by step.
7. Starter with a current limit of 10 A, engine without fuel.
