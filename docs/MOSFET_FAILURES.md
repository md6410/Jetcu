# Why the MOSFETs fail (V6.1)

Found by reading the firmware, the NXP PWM driver it was built with, and the PCB netlist. **Nothing was measured.** The
numbers are estimates. Data of the FD6288Q and the IPB044N15N5 comes from their datasheets. The TPHR8504PL datasheet could
not be opened, so its gate charge and threshold come from distributor pages.

`rt.c` means `firmware/Keil/RTE/Device/MIMXRT1064DVL6A/RT1064DVL6A.c`. Codes such as H1 refer to [`REVIEW.md`](REVIEW.md).

> Do not connect a battery to this board with the present firmware. The converter is dangerous from the moment of power-up,
> even with no motor connected and all motors disabled.

## A. Converter (Q1 to Q4): fails at power-up

The battery terminal `P12` is on the **output** of the converter. The input bus has no terminal of its own. It is only fed
from the starter bridge, or backwards from the battery. A synchronous converter with a battery on its output also works
backwards: it pumps the input bus up to battery voltage / duty.

What happens at every power-up:

1. **50 % duty before any control (F4).** The code sets `MASK = 0xFFFF`, but `PWM_Init()` clears the mask again and forces the
   change, so the outputs are active. When the 10 V gate supply comes on at the end of `initializeHardware()`, the bus is
   pumped towards 50 V from a 25 V battery.
2. **D21 (27 V) sits on the switch node (H4).** It conducts whenever the high side is on. When it fails, it fails as a
   short, and the next high side pulse shorts the bus through Q1/Q2.
3. **Low side fully on for at least 13 ms (F20).** The control thread has the highest priority and runs before the first
   voltage is measured. It reads 0 V, treats that as "off" and sets duty 0, which in complementary mode means low side
   on. The battery is then shorted through `L1`: 100 A after about 0.13 ms with 33 µH, or 0.013 ms with 3.3 µH.
4. **Runaway above the setpoint (F21).** Duty is 28 V / input voltage. If the battery measures a little more than 28 V, the
   loop lowers the duty, which pumps the input higher, which lowers the duty again. It only stops at 10 % duty, ten times the
   battery voltage. The transistors are rated 150 V, and the starter bridge is on the same bus.

### When the battery is disconnected

The owner reports that the low side MOSFET burned whenever the supply on the consumer side was lost suddenly, and that the board only
survived with the battery connected. The code and circuit explain this:

1. **Almost no output capacitance.** `BUCK_OUT` and +28 have about 50 µF together. Without the battery, 20 A in `L1` lift the
   output to roughly 45 V to 60 V. `D3` (27 V) and the 40 V pump MOSFETs are on that line.
2. **The loop answers with the low side.** Above 28 V the code lowers the duty to as little as 10 %, so the low side
   is on for 90 % of the time. The current reverses through it. The measured value is up to 100 ms old (F5), so this goes on long after
   the voltage has changed.
3. **The gate supply collapses.** It comes from the same 28 V line. The FD6288Q blocks only below 4.3 V, but the IPB044N15N5
   needs about 5.6 V just to switch. In between, a MOSFET is half on and overheats (H20).
4. **Below 10 V input the low side is switched fully on** (F4), which shorts the output through `L1`.

A battery hides the first three points, because it holds the voltage steady.

## B. Pump and separator inverters (Q6, Q7): fail at motor start

1. **Both transistors of a half bridge conduct together (H18).** Each gate has 16 Ω and no turn-off diode. With about
   103 nC gate charge plus the 2 nF fitted, turn-off takes roughly 370 to 510 ns. The driver guarantees only
   100 ns of dead time (200 ns typical, 300 ns maximum), and the 15 ns in the firmware (`PWM_DEAD_TIME 20`) add almost nothing. About
   280 to 460 ns is needed. The overlap occurs in complementary mode, which
   `openLoopFOC()` uses for the whole start, on three phases at 96 kHz.
2. **No capacitor on their supply (H1).** Each of those current pulses, and each commutation, becomes a voltage spike on 40 V
   transistors.
3. **The start drives far too much current (F13).** 7.5 % amplitude into the configured 0.12 Ω motor is about 16 to 32 A peak
   at 25 V, for 12.5 s, and it ends at only about 480 RPM. The back-EMF there is about 0.2 V, too small to detect.
4. **Then it switches to closed loop on noise (F1, F3).** The comparator commutates on every spike while the rotor stands
   still. Duty comes straight from the potentiometer. Current is duty x voltage / resistance: about 50 A at 25 %, 105 A at
   50 %, 210 A at 100 %.
5. **A stalled motor stays powered (F2).** After one second the code only sets the displayed speed to 0.
6. **At 6000 RPM the duty is corrupted (F19).** `setBldcFrequency()` passes the 16 bit duty to an 8 bit percent field, so
   only the low byte survives. For 61 % of all values the result is above 100 %. The compare values then lie outside
   the counter range and the output stays as it was, possibly fully on, until the next update up to 5 ms later.

## C. Starter inverter (Q8, Q9)

The same firmware as B, with no current sensor (H2), on the bus that A can pump up. Gate timing is less critical here, but not safe
either: about 5 to 160 ns is needed, and the driver guarantees 100 ns. The motor constants are copies of the separator's.

## Order of repair

| Step | What | Board or code |
|---|---|---|
| 1 | Converter off: both sides off at start, on fault and at "duty 0". Never run backwards | Code |
| 2 | Remove D21, replace D3 | Board |
| 3 | Dead time 700 ns to 1 µs, then reduce it by measurement | Code |
| 4 | Capacitors directly at the bridges Q6/Q7. Turn-off diode and smaller resistor at each gate | Board |
| 5 | Current limit in hardware through the PWM fault input, stall detection, duty ramp | Both |
| 6 | New start: current-limited alignment and ramp to a speed with usable back-EMF | Code |
| 7 | Commutation with delay, blanking and plausibility check | Code |

Steps 1 to 3 come before power is applied again. The first test is at 12 V from a supply limited to about 0.5 A, without a
motor, measuring both gates of one half bridge.
