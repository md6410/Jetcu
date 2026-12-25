# Jetcu libraries

Plain C99 libraries, made to be copied into other projects. No RTOS, no memory allocation, no libm and no vendor files.
Only `port/` knows a certain microcontroller.

| Folder | What it does | Depends on |
|---|---|---|
| `base/` | Small maths: clamp, sine, arc tangent, tables, filters. One header | nothing |
| `motor/` | Brushless motor control: FOC or six-step (ESC), without position sensor, with motor identification | `base` |
| `power/` | Step-down converter with up to four phases between a generator and a battery, in both directions. Rectifier for a generator with less heat | `base` |
| `comm/` | Protocols as tables for CAN and serial, ready ones for turbines, frames with check value | `base` |
| `param/` | Table of settings with limits, safe storage in two places, an EEPROM that nobody waits for | `comm` |
| `sense/` | Vibration of a machine with one shaft, drivers for ICM-42688-P, BMP390, MAX31865, MAX31856, ACS37800, ADC128S102 and NTC | `base` |
| `update/` | A new program from anywhere, with the old one as a way back. Survives a power cut at any moment | nothing |
| `mcu/rt1064/` | The i.MX RT1064 itself: start-up, clocks, pins, time, watchdog, serial, CAN, SPI, I2C, writing its flash | nothing |
| `motor/port/rt1064/` | Runs up to four motors on an i.MX RT1060 / RT1064 | `motor` |
| `update/port/rt1064/` | The loader for the RT1064 and its places in the flash | `update`, `mcu/rt1064` |
| `power/port/rt1064/` | Runs a converter with two phases next to these motors, and the bridge of one motor as rectifier | `power`, `motor` |

Build with `-I firmware/lib` and compile the `.c` files of the folders you use.

## Protocols

`jl_proto.h` works from tables: which message, how often, which value sits at which bits, scale, check value. The same table
sends and receives. A new protocol needs no new code, and a table can also come from the web page while the ECU runs
([format](comm/proto.md)).

| Ready in `jl_turbine.h` | Based on | State |
|---|---|---|
| `jl_swiwin`: Swiwin "ZK", serial | Swiwin's published program of 2020 | not tried with a real ECU |
| `jl_tj100` with `jl_canas`: CANaerospace registers | the owner's V6.1 program: same registers, messages, node 16, 50 kbit/s | not compared with a factory ECU |
| `jl_turbine_can`: simple messages for own devices, 500 kbit/s | our own | tested on the PC |
| MAVLink `EFI_STATUS` for autopilots | MAVLink definition | checked against the official Python library |

## Settings

A `jl_param` table gives each value a name, unit, standard value and limits. It serves storage, communication and the web
page. Values are stored with a hash of their name, so a new program version keeps the old settings.
`jl_store_write()` uses two places in turn: a power cut while writing leaves the older record.
`jl_eeprom` keeps a copy of the EEPROM in RAM and writes one page at a time in the background, so saving never holds up a
running machine. Every page is read back.

## Vibration

`jl_vibe` splits the acceleration into the part at shaft speed (imbalance), twice and half of it, and the rest (bearings,
rubbing). It keeps a map over speed, finds resonances in it, and compares every speed with the healthy machine.
The sensor drivers are written from the data sheets and **not tried on real parts**.

## Motor

```c
#include "motor/jl_motor.h"

jl_motor m;
jl_motor_init(&m, &config, &board);       /* config: motor and limits, board: timing and sensing */
jl_motor_speed(&m, 20000);                /* or jl_motor_current(), jl_motor_duty(), jl_servo_update() */

/* in the ADC interrupt of this motor: */
jl_motor_step(&m, &sample, &output);
```

`config.mode` selects FOC (0), six-step (1), or FOC that changes to six-step by itself (2). `jl_motor_config_error()` returns a text that says what is wrong with a
configuration, or 0. `jl_motor_identify()` measures resistance, both inductances, magnet flux and inertia.

**FOC:** reads the two best of three low side shunts in every period, flux observer with PLL, current control calculated from
the measured motor data, dead time compensation, maximum torque per ampere, field weakening, automatic change
between continuous and clamped modulation (a third less switching), catches a motor that is already turning.

**Change to six-step (mode 2):** after a failed start, a lost rotor or too much current in FOC the motor starts again in six-step and stays there until it is stopped.
The motor stands still for a moment during this (0.4 s in the simulation until the old speed is reached). A short circuit ends in a fault in both modes. `m.sixstep` tells what drives the motor now, `m.fallbacks` counts.
Six-step can follow up to 80000 / pole pairs RPM at 40 kHz control; above that the speed is held there.

**Six-step:** needs the three phase voltages. An output that only does six-step can do with one current for all three phases (`JL_ADC_ISUM`). Commutation is timed by hardware, start from the back-EMF of the first turn.

**One shunt:** FOC, six-step and the measurement of the motor also work with a single shunt in the ground line of the bridge (`board.one_shunt`).
It is sampled twice per period. Where the pulses begin too close together they are moved apart, and the calculated ripple is taken away. A state of the
bridge has to last `board.window`, at most 0.12 of the PWM period. In the simulation all tests of three shunts pass, with 0.2 to 0.3 A error
at 40 to 25 kHz. It cannot find a ground fault, and costs 60 % more calculation.

**Speed without current:** with the phase voltages, `m.rpm` is also right while the bridge is off and something else turns the
motor. It needs about 1 V per phase.

### RT1064

`mcu/rt1064/` brings the processor up without vendor files. `rt1064.ld` is for a program that has the flash for itself, the other two linker scripts are for a loader
and its program, see [Updates](#updates). `rt1064.sct` is all three for Keil. `board/v7/` shows how to use them. Large variables that are not used often: `JL_RT_SLOW`.
A crash (fault, unexpected interrupt, `jl_rt_panic()`) calls `jl_rt_crash_hook()`, which has to make the machine safe, then the
processor restarts and `jl_rt_last_crash()` says what happened. Tried in the simulator Renode, **not on a real processor**.

`jl_rt1064_motor` is a table: which PWM unit, which ADC channels, which trip inputs. See the header.

| Without the CPU | Done by |
|---|---|
| Three PWM pairs with dead time, all new values in the same period | FlexPWM |
| Sampling exactly in the middle of the low side on-time | FlexPWM submodule 3, crossbar |
| Up to 8 conversions in pairs on both ADCs, results stored | ADC_ETC |
| Outputs off after a trip, also with a stopped clock or a hanging program | FlexPWM fault inputs |
| Six-step switch-over at the calculated time | QTimer3, crossbar, FORCE |
| Motors shifted against each other | start values of the FlexPWM counters |
| Both samples of a single shunt, each at its own time | FlexPWM submodules 2 and 3, crossbar, two triggers of ADC_ETC |

The CPU gets one interrupt per motor and control period. The calculation itself (Clarke, Park, observer, controllers) has no
hardware unit on this chip. Counted in QEMU (`tests/run_target_tests.sh`): about 900 instructions for a step of FOC, 550 for
six-step, 1400 and 650 with one shunt. At 600 MHz that is roughly 1.5 to 2.5 µs, so three motors with 20 kHz control need about a tenth of the CPU, four
with 40 kHz about a third. **An estimate: the time is not measured on the chip.** Place the functions marked `JL_FAST` in ITCM.

**One shunt on the RT1064:** `JL_ADC_IDC` in the first slot, and `first_trigger`. One such motor uses ADC1 and the other ADC2, half a period apart, so they
never wait for each other. A phase without an ADC pin is calculated from the star point (`JL_ADC_STAR`). If the calculation is not ready before the period is over,
the next sample does not count and `jl_rt1064_late()` goes up. Slow signals can take turns in one slot (`aux_list`).

DMA for the ADC results was left out on purpose: they are four register reads, and a DMA transfer would only add delay.

### Converter

`power/jl_buck.h` steps the voltage of a generator down and charges a battery (`JL_BUCK_DOWN`), or connects the battery to the input so
that a starter can run from it (`JL_BUCK_PASS`).

```c
jl_buck_init(&b, &config, &board);
jl_buck_command(&b, JL_BUCK_DOWN);     /* any time */
jl_buck_step(&b, &sample, &out);       /* once per control period, about 550 instructions */
```

- **The battery may disappear at any moment.** Each low side opens before its current would reverse, so nothing is ever pumped from the
  output back into the input. That is what destroys MOSFETs in simple synchronous converters.
- Voltage control with a current limit per phase. A weak generator gets less load instead of being pulled down. Soft start.
- Hardware limits end a pulse without the program. Trips that go on, a short circuit, a shorted MOSFET and a wrong signal switch off for good.
- `short_input` asks for a shorted generator when its voltage is too high.
- The bootstrap supplies of the high sides are kept charged, also while they stay on.

Tested on a simulated power stage, edge by edge with dead time, diodes, ripple and tolerances: 300 times the battery is lost at a random
moment. With 28 V wanted, the output stays below 30 V and the input does not rise. **Not tried on real hardware.**

### Rectifier

A motor that is turned from outside is a generator, and the diodes in the MOSFETs of its bridge rectify. That works by itself but
wastes some 0.7 V per diode. `power/jl_rectifier.h` switches each MOSFET on while its diode conducts.

```c
jl_rectifier_init(&r, &config);
jl_rectifier_enable(&r, true);
jl_rectifier_step(&r, currents, angle, hz, &out);   /* once per PWM period, about 1100 instructions, 1900 at most */
```

- No data of the generator are needed. The module learns the shape of the current over a turn from the low side shunts, and takes the times from it.
- Each MOSFET switches once per turn, not with the PWM frequency: hardly any switching losses.
- **A MOSFET that stays on too long would feed the bus back into the generator.** So each one opens 11 degrees before the calculated end, the
  rest is done by the diode. Little current, less than six samples per turn, a wrong signal or a trip: diodes only, and a new try later.
- `power/port/rt1064/jl_rectifier_rt1064.h` uses the bridge of a motor of `jl_motor_rt1064.h` while that motor is off.

Tested on a simulated generator and bridge: 80 V and 17 A give 5.6 W in place of 22.5 W, 55 V and 25 A give 11.5 W in place of 36 W. With exactly
9 or 12 samples per turn it is about half. The tests cover many random generators, load steps, a load that disappears, a running-up and a dying
engine: the current never went backward by more than 15 A, for less than a turn. **Not tried on real hardware.**

### What is proven

Tests with a simulated inverter and motor (dead time, noise, offset, saturation, trips), with registers in memory and with
sanitizers: `tests/run_host_tests.sh`. **Nothing has run on a real motor yet.** Start on the bench with a current-limited
supply and a small motor.

## Updates

`jl_update` is for a processor that runs its program directly from the flash. A small loader is the first program after a reset. It is never replaced, and it
works with three places: RUN (the program is always linked for this one), NEW and OLD. A journal in the flash says what is going on.

```c
jl_update_flash f = jl_update_rt1064("V7");
const char *error = jl_update_install(&f, file, length);      /* checks the file, writes it to NEW */
if (!error) jl_rt_restart();
/* the loader: RUN to OLD, NEW to RUN, start. The new program, when it is sure that it works: */
jl_update_confirm(&f);
```

- Without `jl_update_confirm()` the old program comes back at the fourth start. The loader starts a watchdog of 8 s, which also catches a program that hangs at once.
- The loader checks RUN at every start with a CRC-32. A damaged program is replaced by OLD, or by NEW.
- Every step can be done again, so a power cut does no harm. Tested on the PC with a power cut at every single operation of the flash, with many cuts in
  one update, and with a flash that does not do what it should.
- A file is refused if it is damaged, for another board, or linked for another place. **It is not signed:** who can send files can load a program.
- On the RT1064 (`mcu/rt1064/jl_rt_flash.c`) nothing else happens while the flash is written, not even an interrupt: up to 2 s per 64 KB by the data sheet, normally 0.15 s.
  So never while a machine runs.
- Your own project: put `JL_UPDATE_RT1064_HEAD("name", "version");` into one file, link with `rt1064_slot.ld`, and take the steps from `board/common/board.mk`.
  The check value counts gaps between the parts of the program as 0xFF, like erased flash. For Keil: `board/v7/keil/` and `board/common/keil/`.

The whole way is tried in the simulator Renode: transfer, copying, start, going back. **Not on a real processor.**
