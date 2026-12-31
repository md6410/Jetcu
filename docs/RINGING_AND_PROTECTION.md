# Frequencies, filters, ringing and protection

Second look at the power stages of V7 and V6.1. **Calculated and simulated in ngspice, nothing measured.** `python3 tools/ringing_sim.py` repeats the simulation.

The MOSFET models are fitted by hand, they are not models of the manufacturers. IPF067N20NM6 and UCC21540 use values of their datasheets (gate resistance 2.8 Ω, transconductance 65 S,
recovery charge 364 nC at 1000 A/µs). The Toshiba parts are product page values and estimates, and the wiring inductance is assumed (10 nH at the converter). Each result has a lowest value (no recovery charge in the body diode) and a highest one. Avalanche is left out, so a value above the rating means "would go into avalanche".
Use it to compare, and decide with an oscilloscope.

## To change

**1, 2 and 3 are in the schematic since draft 8, 5 since draft 9, 4 is in the program.** 6 to 8 are open.

| # | Board | Finding | Proposal |
|---|---|---|---|
| 1 | V7 | **Converter: 3.3 Ω switches on too fast.** The low side MOSFET (200 V) sees 183 to 300 V at 80 V, and 208 to 334 V at 100 V. The table in [`BOARD_V7_POWER.md`](BOARD_V7_POWER.md) only counts the high side switching off, which is harmless here (92 V) | `R207`, `R210`, `R224`, `R227`: start with 10 Ω. Fit the damping at both phases with 4.7 Ω and 2.2 nF 250 V C0G. Then 97 to 147 V at 80 V, 106 to 154 V at 100 V. Costs about 4 W at 80 V. Lower the 10 Ω only by measurement. If the peak is still high: 15 Ω, 80 to 114 V at 80 V |
| 2 | V7 | Damping resistor, 1 W: 2.2 nF make 1.1 W at 80 V and 1.8 W at 100 V, at 80 kHz | 3 W part, or two in parallel |
| 3 | V7 | **Pump and separator:** 62 V on 60 V MOSFETs at 20 A | On-resistors (5.1 Ω) to 33 Ω and damping 2.2 Ω with 4.7 nF: 46 V. Damping loss only 0.15 W |
| 4 | V7 | Converter trip: 29 A nominal, 26.5 A at worst. At 40 A output the peak is 25.7 A at 100 V, and 27.2 A with an inductor 20 % below its value: it can trip without a fault | **Done:** the V7 program refuses `power.out_i_max` above 36 A. More only after measuring the inductor and the trip |
| 5 | V7 | A motor wire to ground is not seen by any fast protection (already in [`BOARD_V7_REVIEW.md`](BOARD_V7_REVIEW.md)) | **Done:** current sensor TMCS1123 in the plus supply of each bridge, see below |
| 6 | V6.1 | **Pump bridges as built:** 51 V at 18 V and 68 V at 28 V, on 40 V MOSFETs. With the capacitors on wires still 43 V at 18 V | Fit the capacitors **and** TPH1R306PL before the first motor, also for 18 V. Otherwise stay at 12 V |
| 7 | V6.1 | With TPH1R306PL and capacitors still 60 V at 28 V, no reserve | Add 2.2 Ω with 4.7 nF from each phase to ground, at Q7 |
| 8 | V6.1 | Converter damping `R23`/`C17` and `R38`/`C21` (10 Ω, 5 nF, 60 kHz): 1.9 W each at 80 V, 3 W at 100 V | Matters only when the converter is used: 2.2 nF or a larger resistor |

## Switching frequencies

| Stage | Frequency | Judgement |
|---|---|---|
| V7 converter | 80 kHz, two phases | Good. Ripple 10.3 A at 80 V, 11.5 A at 100 V per phase. With 10 Ω at the gates 60 kHz saves heat but raises the ripple by a third, and then the trip limit is too low |
| V7 pump, separator | 40 kHz | Good: 17 PWM periods per electrical turn at 20000 RPM and 7 pole pairs |
| V7 starter | 20 kHz while starting, one switch per turn as generator | Good |
| V6.1 pump, separator, new program | 25 kHz | Right for one shunt |
| V6.1, old program | 96 kHz motors, 60 kHz converter | Too fast for 16 Ω gates |

The output filter of the V7 converter (11 µH, about 2.4 mF) resonates near 1 kHz, far below the switching frequency.

## Filters

| Filter | Values | Time constant | Corner | Judgement |
|---|---|---|---|---|
| V7 shunt, motors | 2 x 10 Ω, 47 nF | 0.94 µs | 170 kHz | Good. Fits 1 nH at 1 mΩ. Phase error 0.8° at 2.3 kHz |
| V7 shunt, converter | 2 x 10 Ω, 10 nF | 0.2 µs | 800 kHz | Good, there the inductor keeps the current smooth |
| V7 amplifier to ADC | 100 Ω, 1 nF | 0.1 µs | 1.6 MHz | Good |
| V7 driver inputs | 51 Ω, 100 pF | 5 ns | 31 MHz | Good |
| V7 trip lines | 2.2 kΩ, 100 pF | 0.22 µs | 720 kHz | Good. The PWM unit adds no filter to the trip itself, so noise here switches off at once |
| V7 phase voltages | 2.1 kΩ, 100 pF | 0.2 µs | 750 kHz | Good |
| V7 bus voltages, 100 V / 28 V | 1 nF | 2.2 µs / 7.1 µs | 74 kHz / 22 kHz | Good. The 28 V trip comes about 7 µs late, harmless with 2 mF |
| V6.1 current | 150 pF | about 7 µs in all | | Too slow, to 15 pF (known) |

## Dead time

| Bridge | High side off after | Dead time | Judgement |
|---|---|---|---|
| V7 converter | about 25 ns | 200 ns | Safe. Could become 100 to 120 ns after measuring, less diode heat |
| V7 pump | about 220 ns | 200 ns + 100 to 300 ns in the driver | Safe, at least 80 ns left |
| V6.1, new program | 480 to 720 ns | 700 ns + 100 to 300 ns | Safe, little reserve while the 2 nF are fitted |
| V6.1, old program | 700 ns | 15 ns + 100 to 300 ns | **Both MOSFETs conduct together** |

The gate of the pump low side rises to about 2.0 V while the phase rises. The TPH1R306PL can start to conduct near there. The FD6288Q pulls down too weakly for a slower
turn-on to change that. Keep the gate lines short, and look at this gate first with the oscilloscope.

## Protection

| Protection | V7 | V6.1 |
|---|---|---|
| Overcurrent in hardware | Yes, about 2 µs: 67 A starter, 33 A pumps, 29 A converter | None, only the program |
| Overvoltage 100 V and 28 V | Yes, 109 V and 33 V | None. `D21` and `D3` have the wrong voltage |
| Gate supply too low | Yes, 10.1 V | None (driver stops only at 4.3 V) |
| Reverse current of the converter | Yes, -5 A | None |
| Motor wire to ground | Yes, below 1 µs: 131 A starter, 59 A pumps | No |
| Loss of the battery | 2.35 mF, main switch | None |
| Processor stopped | Watchdog, pull-down at every gate | New program: watchdog and pull-downs |

### Motor wire to ground (V7, draft 9)

The shunts sit below the low sides. Current from the high side into the engine block never passes them. So each bridge has a TMCS1123B1A in its plus supply,
in front of the ceramics. It is a Hall sensor, insulated, and its overcurrent output (0.25 µs at most) pulls the trip line of that bridge directly. No new processor pin, no code: the PWM unit switches
the bridge off and the station reports "hardware trip". An amplifier on a shunt was not used because the INA241A allows 110 V, and the bus can go higher in a fault.

| | Starter | Pump, separator |
|---|---|---|
| Limit, worst case | 112 to 152 A, 131 A nominal | 50 to 69 A, 59 A nominal |
| Highest normal supply current, simulated: phase at its own trip limit, plus ringing between the capacitors | 110 A | 44 A |
| Current at switch-off, estimate for 1 µH of cable and 0.6 µs | about 230 A at 130 V | about 85 A at 28 V |
| The MOSFET allows, single pulse at 25 °C | 552 A (IPF067N20NM6) | Compare with the datasheet of the TPH1R306PL |
| Heat in the sensor | 1.5 W at 40 A | 0.4 W at 20 A |

Limits of this protection: a short directly at the terminal of the board has much less than 1 µH, then the current rises faster and the MOSFET may still fail. Current **below** the limit (a poor contact) is only found
by the program, which checks that the three currents add up to zero. A sleeve on the cables stays necessary.

## Measuring

Ground spring, not a wire, and a probe of 200 MHz or more: the ringing is at 17 to 45 MHz.
Start the V7 converter at 20 V and raise the voltage in steps. **Stop when the low side reaches 160 V**, the pumps at 48 V. If a snubber is chosen anew: add capacitance until the
ringing frequency is halved, that is three times the capacitance of the node, and take the resistor near the impedance of the loop (2 to 5 Ω).
