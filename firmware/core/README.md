# Engine logic

Modes, start, cooling, dry crank, limits, faults and fuel control in plain C99. It uses no hardware, RTOS or library
calls, so the same files run on the ECU and in the tests on a PC:

```bash
tests/run_host_tests.sh
```

It is one part of the ECU program in [`firmware/app/`](../app/README.md).

> **Never run on a board or an engine.** The tests use a simulated engine
> that has the right shape but is not fitted to a real one. They show that the logic is right, not that the numbers are.

| File | What it is |
|---|---|
| `jetcu_core.h` | Everything the ECU code needs: profile, inputs, outputs, state |
| `jetcu_engine.c` | The logic |
| `jetcu_profile.c` | Refuses a profile with missing or contradictory values |
| `profiles/` | One file per engine |

## Use

Call `jc_init()` once, then `jc_step()` at a fixed rate of 100 Hz or more: read the sensors into `jc_inputs`, copy
`jc_outputs` to the hardware. A gap of more than 100 ms between two steps stops the engine.

The hardware layer must keep these promises:

- A standing engine is reported as speed 0 and valid. `valid = false` means that the speed is unknown.
- A drive with speed 0 has all its transistors off.
- The motor drives report their own faults (stall, overcurrent).
- A hardware watchdog closes the fuel valve if `jc_step()` is no longer called. The logic cannot do that itself.

## Behaviour

- **Start:** separator and oil pressure, crank, light, accelerate to idle, check the generator, run. Parts that the
  engine does not have are skipped.
- A START works once per change of the command. It never repeats because it is held, or at power-up. `start_block` says
  why a start was refused.
- **Any trip** closes the fuel valve in the same step, then cools the engine. The next start needs a STOP first, to
  clear the fault.
- **Fuel:** a speed and a temperature controller, the lower one wins, inside the fuel limits for the current speed.
- **Speed signal:** a change faster than the rotor can make counts as a lost signal, so a broken wire does not add fuel.
- **Link lost:** the engine goes to idle and keeps running.

## Add an engine

Copy a file in `profiles/`, declare it in `jetcu_core.h` and add it to the list in `tests/host/test_core.c`. A profile
with `confirmed = false` can crank but gets no fuel. Set it to `true` only when all its numbers come from the engine
manual or from measurements. The two profiles here are not confirmed.
