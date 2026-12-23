# Roadmap

A proposal. The order puts safety first and does as much as possible without the board, because V6.1 is not safe to
power at full voltage.

## 1. Engine logic that runs on a PC

**Done on the PC, not connected to the board.** See [`firmware/core/`](../firmware/core/README.md). Still open: connect it to
the Keil project (needs the speed, temperature and drive functions that are empty now, F6), a hardware watchdog, and
confirmed numbers for the TJ100.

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

Proposal for the power stage: [`BOARD_V7_POWER.md`](BOARD_V7_POWER.md).

Fix H1 to H17. Needed before the layout: generator voltage at idle and at maximum speed, starter current, the pump and
separator motors, and the sensors that are really used.

## 5. Bench, then engine

Hardware cut-off proven first, then motors, then cold crank without fuel, then a start on a stand with a manual fuel
shut-off.

## Before it is announced as open source

- Choose licenses for the code and for the hardware.
- Check the origin of the third-party code: the NXP, Arm and Keil files, `ACS37800` (follows a SparkFun library), the CRC files
  and `MCF8329A` / `MCT8329A`.
- Decide what happens to the two archives. They contain unrelated autopilot code, Windows user names and the Keil license id
  from the build log, and the repository is already public.
