# Review of Jetcu V6.1

Firmware: `Frameware.rar`, last built 2025-12-03. Hardware: `JetcuV6.1.rar`.

This is a review of files only. Nothing was measured on a board and the firmware was not run. Hardware findings come
from the netlist in the PCB file (`hardware/netlist/`) with values from the schematic. Several values there look like
placeholders, so check the fitted parts. Nothing has been fixed yet.

Severity: **S1** can destroy hardware or is dangerous with fuel, **S2** makes a function fail, **S3** should be improved.

`rt.c` below means `firmware/Keil/RTE/Device/MIMXRT1064DVL6A/RT1064DVL6A.c`.

## Why the MOSFETs fail

See [`MOSFET_FAILURES.md`](MOSFET_FAILURES.md): the converter and the motor inverters have different causes, and the converter
is dangerous at power-up even without a motor.

## Hardware

### S1

**H1. The two small inverters have no DC link capacitor.**
Nets `NetF1A_2` (separator) and `NetF1B_2` (fuel pump) connect only the three fuses, the fuse-check resistor `R16` and
the high side transistors `Q6`. There is no capacitor after the fuse. The switched current has to flow through the
fuses and the board to the converters' 4.7 µF capacitors. Each switching edge then causes a voltage spike, and the
TPHR8504PL is rated for 40 V only.
*Fix:* ceramic capacitors directly at each half bridge plus bulk capacitance per inverter, after the fuse. Use 60 V to
100 V transistors. As a test on the present board, solder ceramics and an electrolytic from the drain of `Q6` to the
source side of `Q7`.

**H2. The starter-generator inverter has no current measurement.**
The sources of all three `Q9` go straight to `ACS_GND`. The firmware uses the separator shunt instead
(`STARTER_BLDC_MEASURED_CURRENT`). A turbine starter needs the highest current on the board, and nothing can limit it.
*Fix:* a shunt or Hall sensor for this inverter, and a comparator that switches the PWM off in hardware.

**H3. Starter back-EMF dividers put too much voltage on the processor.**
Each phase goes through 10 kΩ / 1 kΩ (`R7`..`R15`) to a comparator input, with no clamp. That is about 2.5 V at 28 V but
about 8 V at the 95 V limit in the firmware. The input limit is 3.3 V.
*Fix:* size the divider for the highest bus voltage and add clamps and a small filter capacitor.

**H4. A 27 V TVS sits on the switching node of the buck converter.**
`D21` (P6SMB27AT3G) connects `DcDcVS` to ground. This node must swing up to the generator voltage, but the diode starts
to conduct at 25.7 V to 28.4 V. Above that it short-circuits the converter in every cycle.
*Fix:* remove `D21`. The snubber `R38`/`C21` is the right part for this node.

**H5. The TVS on the 28 V output is too low.**
`D3` is the same part, on `BUCK_OUT`. Its stand-off voltage is 23.1 V, so it can conduct continuously at 28 V.
*Fix:* stand-off voltage of 30 V to 33 V. Every part on this bus must then survive the clamping voltage: the TPSM63603
is specified to 36 V and the TPHR8504PL to 40 V, while the schematic note says "50V Maximum".

**H6. The fuel valve and igniter outputs appear to be swapped.**
In the PCB, `IGNITION SWITCH` (processor ball C7) drives the pad named `FuelValve1`, and `FUEL_VALVE_SWITCH` (A7) drives the
pad named `Ignition1`. The fuse-check inputs follow the pads, not the control signals, so the two disagree.
*Fix:* check with a meter and no fuel. Then correct the firmware for this board and the schematic for the next one.

**H7. The buck inductor does not fit the design.**
The schematic says 33 µH, but the footprint is named for SER2915L-332KL, which is 3.3 µH.
- With 3.3 µH, ripple is about 75 A peak to peak (60 V in, 28 V out, 60 kHz).
- With 33 µH in the same series, the core saturates at 2 A to 3.3 A, against a 28 A output limit.

*Fix:* choose frequency, inductance and saturation current together, for the real generator voltage and power.

**H8. All three supply modules show the same feedback resistors.**
The 3.3 V, 5 V and 10 V modules share one sheet with 93 kΩ / 10 kΩ. With a 1.0 V reference that gives about 10.3 V. If the
3.3 V rail were really built this way, the processor would be destroyed.
*Fix:* confirm the fitted resistors (and the reference in the datasheet), then give each module its own values.

**H18. The gates of the pump and separator bridges turn off slower than the dead time.**
16 Ω per gate without a turn-off diode (`R97`..`R104`), about 103 nC gate charge and 2 nF extra. Estimated need 280 to
460 ns, guaranteed by the driver only 100 ns (200 ns typical), so both transistors conduct at each edge in complementary mode.
*Fix:* turn-off diode or a smaller resistor, remove the 2 nF, and a longer dead time in the firmware (F16).

### S2

| Id | Finding | Fix |
|---|---|---|
| H9 | The battery reaches the starter bus only through `L1` and the body diodes of `Q1`/`Q2`. Cranking current heats them, and it also passes through the ACS37800 | Decide how the starter is fed: a separate path, or the converter running in reverse as a boost |
| H10 | Bootstrap diodes SS110 are rated 100 V and see the full bus voltage. The schematic allows 115 V | Fast diode, 200 V |
| H11 | Bootstrap capacitors are polarised 4.7 µF parts | Ceramic X7R, close to the driver |
| H12 | Power-good outputs are open drain but have 10 kΩ to ground (`R66`), so they always read low | Pull up to 3.3 V |
| H13 | The input capacitors of the converter (`C1`, `C2`, `C4`, `C5`) are listed as 47 µF 150 V in 1210, which does not look like a real part | Fix the parts list and calculate the ripple current |
| H14 | The starter pads `StarterV` and `StarterW` are connected to phases W and V | Correct the names. Direction is reversed until then |
| H15 | EGT and inlet amplifiers run from 5 V and can drive 5 V into 3.3 V inputs. `D9`/`D10` do not clamp to 3.3 V | Supply from 3.3 V or clamp |
| H16 | No cold junction compensation for the thermocouple, and the inlet amplifier has a gain of 285 | Use a thermocouple converter with fault detection |
| H17 | No hardware overspeed, overvoltage or watchdog path closes the fuel valve. The base of `Q11` has no pull-down | Independent cut-off that keeps fuel closed unless the processor is alive |
| H19 | The input voltage divider (`R4`/`R3`, 100 kΩ / 3 kΩ) ends at 113 V, so a higher bus voltage is not seen. The generator gives about 100 V according to the owner | Size it for 150 V |
| H20 | The gate driver FD6288Q blocks only below 4.3 V, while the MOSFETs need more than 6 V to be fully on. When the supply falls, they are driven half on | A 12 V supply monitor that switches all bridges off below 10 V |
| H21 | About 50 µF on the 28 V output. Without a battery the voltage cannot be held (see `MOSFET_FAILURES.md`) | At least 2000 µF |

## Firmware

### S1

**F1. Commutation is immediate, without delay or blanking.**
`bldcIRQFunc` (`rt.c:3087`) commutates at the zero crossing itself. Six-step control needs a delay of about 30 electrical
degrees after it. The comparator is also re-enabled at once, so freewheeling spikes after commutation count as the next
crossing.
*Fix:* time the crossings, schedule the commutation with a timer, ignore the comparator during freewheeling and reject
implausible times.

**F2. No overcurrent or stall protection.**
The PWM fault inputs are not connected to anything. `checkBldcRuning` only sets the displayed speed to 0 when the motor
stops, and leaves the bridge switched on.

**F3. Speed control of the motors is disabled.**
The PI controller is commented out, and `rpmSetpoint` is written to the PWM as duty cycle (`rt.c:3322`). A request for
20000 RPM means 30 % duty, whatever the motor does.

**F4. The converter drives the bridge before anything regulates it.**
The PWM starts at 50 % duty during initialisation, and the gate supply is switched on before the control thread runs. With
less than 10 V measured, including the first moments after start, the control loop sets duty 0. In complementary mode
that means the low side is fully on, which shorts the battery through `L1`.
The `MASK = 0xFFFF` in the code does not help: `PWM_Init()` clears it again.
*Fix:* "off" must mean both transistors off.

**F5. The converter regulates on a value that is updated 10 times per second.**
`outPutVolt = adc * (acs / adc)` is simply `acs`, which the main thread reads at about 10 Hz. The loop runs at 500 Hz. If
the ADC value is 0 the result is not a number, and the integrator never recovers.

**F6. The engine cannot be started, stopped or protected yet.**

| Function | Now |
|---|---|
| `setEngineMode()` | Does nothing, so the state machine never leaves STOP |
| `getValidEngineRpm()`, `getEngineRpmBemf()` | Always 0. There is no engine speed |
| `getETG_Sensor()`, `getCIT_Sensor()`, `getINT_Sensor()` | Always 0. There is no temperature |
| `engineRpm()` PID | Always 0 |
| `setFuelRpm()`, `setFuelGateDriverStatus()`, `setDcDc28VEnStatus()` | Empty |
| `setEngineError()`, `clearError()` | Empty. No fault is ever stored or sent |
| Engine, PID and CAN threads | Commented out in `main.c` |
| Watchdog | None |

**F19. The duty is cut to 8 bits when the PWM frequency is switched.**
`setBldcFrequency()` (`rt.c:2560`) puts a 0..65535 duty into `dutyCyclePercent`, a `uint8_t` that expects 0..100. It is
called at 6000 RPM, even though both frequencies are 96 kHz. The output can stay fully on for up to 5 ms.
*Fix:* convert to percent, or remove the switching.

**F20. The first converter step always sees 0 V.**
`dcToDcThread` has a higher priority than the thread that measures, so it starts with "input below 10 V", which means
low side on (F4). That lasts at least 13 ms (21 samples at 0.625 ms).
*Fix:* keep the bridge off until valid measurements exist.

**F21. The converter can pump its input bus up without limit.**
The battery is on the output, and nothing prevents reverse current. With a measured battery voltage above 28 V, the feed
forward `28 / input voltage` and the integrator both lower the duty as the input rises.
*Fix:* switch the low side off at light load or reverse current, and stop on input overvoltage in hardware.

**F7. Once `setEngineMode()` works, a start will cancel itself.**
The first step of the start, cooling and cold crank sequences calls `forceStopEngine()`, which sets the mode to STOP. Turning
the outputs off and changing the mode must be two functions.

*F6, F7, F10, F11 and F17 are solved in the new [`firmware/core/`](../firmware/core/README.md), but the Keil project does not
use it yet. On the board they are still open.*

### S2

| Id | Finding | Where |
|---|---|---|
| F8 | `isLoopReset` is one static variable shared by three motors, so a stopped motor may keep its old duty | `rt.c:3301` |
| F9 | All motors use the pole count of the separator to calculate speed | `rt.c:2898` |
| F10 | Limits are inverted: the voltage check can never be true, and the current setter accepts only values above the maximum | `Safety&Control.c:23` |
| F11 | The current and temperature controllers use voltages as setpoint, and their outputs are not used | `Safety&Control.c:97`, `:165` |
| F12 | ADC1 is read by two threads without a lock, so one can receive the channel of the other | `adcGetValue`, `rt.c:1611` |
| F13 | `openLoopFOC` ramps blindly for about 12 s and blocks its thread, without checking current | `rt.c:3193` |
| F14 | The pot test multiplies a 12 bit value by 65 into 16 bits, so it wraps from full to zero above 1/4 turn | `main.c:160` |
| F15 | The shunt zero is a fixed 2264 counts, while the circuit gives about 2048. It should be measured at start | `rt.c:2111` |
| F16 | Firmware dead time is 1 ns for the converter and 20 ns for the motors. Only the driver's internal 200 ns protects the bridges | board header |
| F17 | Error frames on CAN always carry zeros instead of the error code | `getEED_Message` |
| F18 | Speed is timed with a millisecond clock, too coarse at high speed | `calcBldcRpm` |
| F19 | The core runs at 600 MHz, but the industrial version on the board (MIMXRT1064**C**VJ5B) is only rated for 528 MHz | `RT1064DVL6A.c:201` |

### S3

- Engine limits are fixed at compile time. Supporting several engines needs them as data: an engine profile.
- Board code, motor control and drivers share one 4500 line file, so the logic cannot be tested on a PC.
- There are no tests.
- File names with `&` and spaces make building outside Keil harder.

## Sources for part ratings

- FD6288Q, 200 ns dead time, 1.5 A / 1.8 A: [LCSC](https://www.lcsc.com/product-detail/C328453.html),
  [datasheet](https://shop.mev-elektronik.com/wp-content/uploads/FD6288.pdf)
- SER2900 inductors: [Coilcraft](https://www.coilcraft.com/pdfs/ser2900.pdf)
- P6SMB27A: [Littelfuse](https://www.littelfuse.com/products/tvs-diodes/surface-mount/p6smb/p6smb27a.aspx)
- TPHR8504PL, 40 V: [Toshiba](https://toshiba.semicon-storage.com/us/semiconductor/product/mosfets/12v-300v-mosfets/detail.TPHR8504PL.html)
- TPSM63603, 36 V input, open drain power good: [TI](https://ti.com/document-viewer/TPSM63603/datasheet)

The 1.0 V reference of the TPSM63603 and the 100 V rating of the SS110 are from general knowledge and still need a check
against the datasheets.
