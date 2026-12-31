# Roadmap

A proposal. The order puts safety first and does as much as possible without the board, because V6.1 is not safe to
power at full voltage.

**Order decided by the owner: first the present board V6.1** with FOC on pump and separator, communication and the starter, then board V7. See
[`BOARD_V61_BRINGUP.md`](BOARD_V61_BRINGUP.md).
The program for it is written and runs on a simulated board: [`firmware/board/v61/`](../firmware/board/v61/README.md). Next: the board on the bench.

## 1. Engine logic that runs on a PC

**Done on the PC, not connected to a board.** See [`firmware/core/`](../firmware/core/README.md). Still open: a
hardware watchdog and confirmed numbers for the TJ100.

Move the engine logic into plain C with no hardware calls: modes, start, cooling and cold crank sequences, limits,
faults, and the speed and temperature controllers. The hardware is reached through a small interface.

- Engine profile: one data structure with all limits, times and gains, and which parts the engine has (generator, oil
  separator, fuel pump type, igniter or glow plug). The TJ100 is one profile, a hobby engine another.
- A simple engine simulator on the PC, so that every start, failed start, overspeed, overtemperature and lost sensor
  is a test.
- Fixes F6, F7, F10, F11 and F17.

The TJ100 numbers now in the code (idle, maximum speed, EGT, times) are unconfirmed. They must come from the engine
manual before any profile is used on a real engine.

## 2. Motor drive

- Commutation with timing, blanking and stall detection, first against a simulated motor (F1, F8, F9, F18).
- Current limit and PWM fault path (F2), then closed loop speed (F3).
- Tested on the board from a current-limited 12 V supply, on a small motor, without an engine.

## 3. Converter

- Safe off state and start-up (F4), measurement in step with the PWM (F5, F12), current limit.
- Decide how the starter gets its power (H9).

## 4. Board V7

Selected parts and structure: [`BOARD_V7_POWER.md`](BOARD_V7_POWER.md). In this order:

1. Pin assignment of the RT1064: done, [`BOARD_V7_PINS.md`](BOARD_V7_PINS.md). Schematic: draft 9, also as Altium project, [`BOARD_V7_SCHEMATIC.md`](BOARD_V7_SCHEMATIC.md), reviewed in [`BOARD_V7_REVIEW.md`](BOARD_V7_REVIEW.md). Next: the owner draws the PCB, rules in [`BOARD_V7_LAYOUT.md`](BOARD_V7_LAYOUT.md).
2. Converter test board, including the battery disconnection test.
3. FOC for one pump, then the starter, first against a simulated motor on the PC.
4. Complete board. It also has to fix H1 to H21.

## Software for board V7

Done on the PC: [library](../firmware/lib/README.md), [ECU program](../firmware/app/README.md) and
[web station](../station/README.md), all tested against a simulated engine. Still open:

1. Hardware layer for the RT1064 on board V7: clocks, pins, CAN, serial, SPI, I2C, EEPROM, watchdog. Done and tried on a simulated board, not on a real one: [`firmware/board/v7/`](../firmware/board/v7/README.md).
2. Converter control: done and tried in two simulations, see [`firmware/lib/README.md`](../firmware/lib/README.md). Next: the converter test board, with the
   battery disconnection test. The starter's MOSFETs as a rectifier for the generator: done in the same way. On the bench: look at gate signals and phase
   currents with an oscilloscope, first with `power.rectifier` = 0.
3. Motor control on a small motor at the bench, then with the real starter and pump. The whole order, from the empty board to the engine: [`BENCH_TEST.md`](BENCH_TEST.md).
4. ESP32 program: done and tried in Espressif's emulator together with the ECU program, see [`station/`](../station/README.md). Next: Wi-Fi,
   range and heat on a real module, a development board with the same module is enough.
   The program of the RT1064 can be changed from the Station page too: done, tried on the simulated board.
   Keil project for it: done, tried with clang and on the simulated board, [not in Keil itself](../firmware/board/v7/README.md#with-keil).
5. TJ100 CAN messages are those of the V6.1 program. Open: meaning of register 45 ("Yr") and of the bits in 70 and 71, real
   serial numbers. And a try with a real Swiwin ECU.

## 5. Bench, then engine

Hardware cut-off proven first, then motors, then cold crank without fuel, then a start on a stand with a manual fuel
shut-off.

## Before it is announced as open source

- Choose licenses for the code and for the hardware.
- Check the origin of the third-party code: the NXP, Arm and Keil files, `ACS37800` (follows a SparkFun library), the CRC files
  and `MCF8329A` / `MCT8329A`.
- Decide what happens to the two archives. They contain unrelated autopilot code, Windows user names and the Keil license id
  from the build log, and the repository is already public.
