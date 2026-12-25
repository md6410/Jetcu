# Program for board V7

The complete program for the RT1064: [ECU program](../../app/README.md), [libraries](../../lib/README.md) and what is special
for this board. No vendor files, no operating system.

> **Not tried on a real board.** It runs on a [simulated board](../../../tests/board): start, supply, sensors, settings, serial,
> CAN, all three ways to measure a motor, and restart after a crash. The simulation is only as good as our reading of the data
> sheets. Order for the first power-up: [`docs/BENCH_TEST.md`](../../../docs/BENCH_TEST.md).

```sh
make                                   # needs gcc-arm-none-eabi and python3
RENODE=/path/renode ../../../tests/run_board_tests.sh v7
```

Or with Keil, see [below](#with-keil).

| In `build/` | For what |
|---|---|
| `jetcu_v7.hex` | Loader and program. **The first time**, with an SWD programmer at `J801` |
| `jetcu_v7.ecu` | The program alone. Every later time, from the Station page over Wi-Fi |

The file name does not say what is inside. The page shows the version: date and number of the commit, with `+` if something was changed after it.

| File | What it does |
|---|---|
| `../common/main.c` | Order of everything: every 10 ms the ECU step, in between messages, vibration, saving |
| `power.c`, `supply.c` | Capacitors through resistors, main switch, 12 V of the gate drivers. Three tries, then it stays off |
| `motors.c` | Starter, pump and separator on the PWM units; FOC or ESC as fitted |
| `converter.c` | The converter: battery to starter, generator to battery, shorted generator |
| `sensors.c` | All sensors. One that is missing is told to the station, the rest works on |
| `../common/update.c`, `image.c` | A new program from the station, and the trial after it. Name and version of this one |
| `board_pins.h` | Made by `../common/make_pins.py v7` out of [`pins.csv`](../../../hardware/v7/pins.csv) |

## What works and what does not

- **All parts of a start are there now, but only tried on the simulated board**: cranking through the converter, charging, a lost battery,
  a generator voltage that is too high. The program does not run on a real board before the [bench test](../../../docs/BENCH_TEST.md) is done.
- **Converter:** 25 A to the 28 V side (`power.out_i_max`, up to 40 A). Less from 95 °C on, off at 110 °C. PWM of the motors: 20 or 40 kHz only,
  other frequencies are refused, because converter and motors would measure at the same time.
- **Too much generator voltage:** above 105 V the converter goes off and the starter's low sides short the generator until the engine has
  nearly stopped. This needs the 12 V of the gate drivers, so it does not work without a battery.
- **Generator current:** the MOSFETs of the starter bridge switch on together with their body diodes, above about 6 A. In the simulation the bridge
  then makes 3.6 W in place of 16 W at 25 A output. `power.rectifier` = 0 leaves it to the diodes alone, for comparing on the bench.
- Single parts can be tried from the station: pump, separator, igniter, valve, measuring the motors. For a new board also the gates of each bridge,
  the converter from a lab supply, and the way from the battery to the 100 V side, all without the engine.
- **Engine speed** comes from the voltages of the starter: right from about 1 V per phase on. Below that it shows 0.
- **FOC or ESC** for pump and separator: fit the resistors, then choose the same in the settings (`pump.mode`, `separator.mode`).
  If the two do not agree, the motor does not run. The starter can do both without any change.

## With Keil

`keil/jetcu_v7.uvprojx`, for µVision 5 with Arm Compiler 6 (made for 6.22) and the pack `NXP.MIMXRT1064_DFP`, the same as for V6.1.
No other packs, no C library. It has the same source files as the Makefile and two targets:

| Target | What it is | How often |
|---|---|---|
| `Loader` | Starts the program and does the updates | Once per board, **first**. It also clears the memory of old updates |
| `Jetcu V7` | The program | Every time |

1. Options for Target, Debug: choose the programmer (J-Link: SW, 4 MHz to begin with). In both targets.
2. Target `Loader`: Build, Download. 3. Target `Jetcu V7`: Build, Download.

After every build `../common/keil/finish.ps1` runs by itself. It looks at the finished program (vector table, places in the memory, boot header) and writes the check value
into it, because the loader starts nothing without one. If it says "Do NOT load this program", then do not. It also makes `keil/Objects/jetcu_v7.ecu` for the
Station page.

**In the debugger:** at a breakpoint the PWM of motors and converter goes off, but the fuel valve, the igniter and the main switch stay as they are, nobody watches the
engine, and the generator is no longer shorted when its voltage is too high. So never with an engine that runs.

A new source file: put it into its folder, then `python3 ../common/keil/make_project.py v7`. It changes only the file lists in the project.

> **Never opened in Keil yet.** `tests/run_keil_tests.sh` builds the project with clang, which Arm Compiler 6 is made from, and runs the result on the simulated
> board. The linker file and the options are compared with the manuals of Arm and Keil. What that cannot show: whether µVision and the linker of Arm accept every line. If the first build says anything, the text of the window
> "Build Output" is what is needed.

## New program over Wi-Fi

Station page, "Update of the ECU". Only with the engine off. The file is checked completely before anything is written. Then the ECU restarts, and the
loader keeps the old program and copies the new one to its place. That takes about three seconds, and the page stays connected.

The new program is on trial for 10 seconds: it has to run, with good clocks, and to hear the station. Until then the engine cannot be started. If it hangs, crashes or
hears nothing, it is started three times, and then the old program comes back by itself. This takes up to three minutes. A button brings the old one back at any
later time too. A power cut at any moment does no harm: the loader goes on at the next start.

Not possible this way: a new loader, and an update of a board whose program cannot be reached any more. For both use the programmer. The files are not
signed: who knows the Wi-Fi password can load a program.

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

Follow [`docs/BENCH_TEST.md`](../../../docs/BENCH_TEST.md), step by step. It starts with 13 V and 0.3 A, and proves every protection before any motor or the
converter gets energy.
