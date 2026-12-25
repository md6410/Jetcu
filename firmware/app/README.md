# ECU program

Everything the ECU does, without hardware access: settings, engine logic ([`core/`](../core/README.md)), vibration, automatic
tuning, protocols and the messages to the web station. The same files run in the tests, in the browser demo and on the ECU.

> **Not tried on a real board yet.** For boards V6.1 and V7 there are complete programs, see [`board/v61/`](../board/v61/README.md) and [`board/v7/`](../board/v7/README.md). It runs
> on a simulated board. The simulated engine is not fitted to a real one.

| File | What it is |
|---|---|
| `ecu_app.h` | `ecu_init()`, `ecu_step()` 100 times per second, and what goes in and out |
| `ecu_app.c` | Commands from station, bus, RC signal or analog input; all measured values; saving |
| `ecu_params.c` | The table of 268 settings and two presets |
| `ecu_tune.c` | Automatic runs, see below |
| `ecu_link.c` | [Messages to the station](../../docs/STATION_LINK.md) |
| `sim/` | Simulated engine with faults: imbalance, rubbing, worn bearing, flame-out, lost sensors |

## Settings

There are two copies. Changes go to `edit`. They become `active` only if everything together makes sense; until then the old
ones stay in use, START is refused and the station shows why. What could be dangerous while running is locked then.
A preset or an import clears "values confirmed", and without that the engine gets no fuel.

## Automatic runs

Results are proposals until they are accepted, and that is only possible with the engine off. A run stops if nobody watches it.

| Run | What it does |
|---|---|
| Survey | Goes from idle to full speed in steps. Gives the fuel table and the speeds with resonance |
| Governor | Moves the fuel a little at one speed, identifies the engine and calculates the gains |
| Motor | Measures resistance, inductances, flux and inertia of starter, pump or separator |
| Throttle | Learns the ends of the RC or analog signal |

## Vibration and air

- **Speeds to avoid:** a target inside such a band moves to its edge, and the engine passes through the band quickly.
- **Damage:** too much vibration, much more than the healthy engine at the same speed, or a sudden jump. Warning, idle or stop,
  as set.
- **Air pressure and inlet temperature** correct the fuel limits and the start ramp. If a sensor is lost while running, the last
  correction stays.

## By hand

A knob between pin 4 (10 V) and ground (pin 7) of the aircraft connector, its slider at pin 3. Set the command source to the
analog input and run the throttle calibration once. The engine starts with one second at full and back to zero, or with a switch
from pin 1 to ground (`command.switch`); opening that switch stops it. If the ground wire of the knob breaks, the voltage would
jump up: such a jump is not followed, the engine goes to idle. A broken signal wire also means idle.

STOP is accepted from every source, START only from the chosen one.
