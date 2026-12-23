# Jetcu libraries

Plain C99 libraries, made to be copied into other projects. No RTOS, no memory allocation, no libm and no vendor files.
Only `port/` knows a certain microcontroller.

| Folder | What it does | Depends on |
|---|---|---|
| `base/` | Small maths: clamp, sine, arc tangent, tables, filters. One header | nothing |
| `motor/` | Brushless motor control: FOC or six-step (ESC), without position sensor, with motor identification | `base` |
| `motor/port/rt1064/` | Runs up to four motors on an i.MX RT1060 / RT1064 | `motor` |

Build with `-I firmware/lib` and compile the `.c` files of the folders you use.

## Motor

```c
#include "motor/jl_motor.h"

jl_motor m;
jl_motor_init(&m, &config, &board);       /* config: motor and limits, board: timing and sensing */
jl_motor_speed(&m, 20000);                /* or jl_motor_current(), jl_motor_duty(), jl_servo_update() */

/* in the ADC interrupt of this motor: */
jl_motor_step(&m, &sample, &output);
```

`config.mode` selects FOC (0) or six-step (1). `jl_motor_config_error()` returns a text that says what is wrong with a
configuration, or 0. `jl_motor_identify()` measures resistance, both inductances, magnet flux and inertia.

**FOC:** reads the two best of three low side shunts in every period, flux observer with PLL, current control calculated from
the measured motor data, dead time compensation, maximum torque per ampere, field weakening, automatic change
between continuous and clamped modulation (a third less switching), catches a motor that is already turning.

**Six-step:** needs the three phase voltages. Commutation is timed by hardware, start from the back-EMF of the first turn.

### RT1064

`jl_rt1064_motor` is a table: which PWM unit, which ADC channels, which trip inputs. See the header.

| Without the CPU | Done by |
|---|---|
| Three PWM pairs with dead time, all new values in the same period | FlexPWM |
| Sampling exactly in the middle of the low side on-time | FlexPWM submodule 3, crossbar |
| Up to 8 conversions in pairs on both ADCs, results stored | ADC_ETC |
| Outputs off after a trip, also with a stopped clock or a hanging program | FlexPWM fault inputs |
| Six-step switch-over at the calculated time | QTimer3, crossbar, FORCE |
| Motors shifted against each other | start values of the FlexPWM counters |

The CPU gets one interrupt per motor and control period. The calculation itself (Clarke, Park, observer, controllers) has no
hardware unit on this chip. Counted in QEMU (`tests/run_target_tests.sh`): about 850 instructions for a step of FOC, 480 for
six-step. At 600 MHz that is roughly 1.5 to 2.5 µs, so three motors with 20 kHz control need about a tenth of the CPU, four
with 40 kHz about a third. **An estimate: the time is not measured on the chip.** Place the functions marked `JL_FAST` in ITCM.

DMA for the ADC results was left out on purpose: they are four register reads, and a DMA transfer would only add delay.

### What is proven

Tests with a simulated inverter and motor (dead time, noise, offset, saturation, trips), with registers in memory and with
sanitizers: `tests/run_host_tests.sh`. **Nothing has run on a real motor yet.** Start on the bench with a current-limited
supply and a small motor.
