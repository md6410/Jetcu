# Board V7: power stage proposal

Requirements from the owner: about 100 V from the generator, 28 V at 30 A for the aircraft plus the pumps, two-phase converter,
FOC for the pumps and if possible for the starter.

**A proposal, not a finished design.** Numbers are calculated, not simulated or measured. Data of the MOSFETs IPB068N20NM6,
the inductors, the UCC21540 and the MCF8329HS was checked in their datasheets. The LTC7810 and BSC028N06NS data comes from product and
distributor pages and still has to be checked.

## Decisions that depend on the engine

| Question | Why it matters |
|---|---|
| At which speed are the 100 V reached, and is it measured with or without load? | Sets every voltage rating. Assumed here: 100 V at 60000 RPM, so 50 V at idle |
| How much power can the generator give? | 30 A at 28 V is 840 W, plus pumps about 1.1 kW. PBS lists 650 W for the TJ100, which is about 21 A in total after losses |
| Battery voltage and highest starter current | See "Starting" |
| Voltage, current, speed and pole pairs of each pump | Sets the pump bridges and the FOC controller |

## Were the old MOSFETs wrong for 100 V?

Partly, and it is not the main reason for the failures (see [`MOSFET_FAILURES.md`](MOSFET_FAILURES.md)).

- Starter and converter: IPB044N15N5, 150 V. At 100 V this leaves too little room for ringing, overspeed and load
  dump. Use 200 V.
- Pump and separator: TPHR8504PL, 40 V on the 28 V bus. Too low. Use 60 V, and keep the 28 V bus below 45 V in every case.

New MOSFETs alone would fail as well, as long as the faults in that document are present.

## Structure

```
generator/starter <-> bridge, 200 V, FOC <-> 100 V bus -> two-phase buck, own controller -> 28 V bus -> load, battery
                                               ^                                              |      -> pump bridges, 60 V, FOC
                                               +-- switched start path with current limit <---+
```

Three changes of principle:

1. **The converter gets its own controller chip and does not depend on firmware.** It limits current in every cycle and
   never pumps energy back from the battery. The processor only enables it and reads its state.
2. **The starter gets its own path from the battery.** It no longer runs through body diodes and `L1` (H9).
3. **Every bridge switches itself off in hardware** on overcurrent, without waiting for software.

## Two-phase converter

Designed for 40 A in total (30 A plus pumps), 20 A per phase, 40 V to 125 V input.

| Item | Value | Reason |
|---|---|---|
| Controller | LTC7810: two phases, 4.5 V to 140 V, 150 V maximum, current mode, pulse skipping | Fits the task in one chip. The bus must stay below 140 V |
| MOSFET, 2 high and 2 low | IPB068N20NM6: 200 V, 6.8 mΩ, 73 nC | One high and one low side per phase, nothing in parallel |
| Frequency | 100 kHz | At 150 kHz losses rise by about a third |
| Inductor per phase | Coilcraft AGP4233-223ME: 22 µH, 2.95 mΩ, 32.8 A at 10 % inductance drop, 34 A RMS at 40 °C rise | Ripple 9 A at 100 V, peak 25 A in normal use, so the current limit has to be below 32 A. AGP4233-153ME (15 µH, 45 A) leaves more room at 13 A ripple. Too small: VER2923 and SER2918H with 15 µH or 22 µH |
| Estimated MOSFET loss | about 28 W at 100 V and 40 A | Needs a heat path to the housing |
| Input ceramic or film | 20 µF to 40 µF effective at 100 V, rated 200 V or more, at the MOSFETs | Two phases cut the ripple current from about 18 A to 10 A RMS |
| Input bulk | about 400 µF, 160 V or more | Takes 1 ms of full power after a sudden load drop, from 100 V to 125 V |
| Output | about 100 µF ceramic plus 1000 µF, 50 V or more | Remaining ripple about 6 A at 100 kHz |

**Overvoltage on the 100 V bus.** A permanent magnet generator cannot be switched off. If the load disappears or the engine
overspeeds, the bus rises. Above about 125 V, a comparator must act without software: either switch on a brake resistor, or
short the generator with all three low side MOSFETs. The second needs no extra parts, but only works if the MOSFETs
can carry the short-circuit current of the generator. A TVS alone is not enough.

**If the generator really gives only 650 W,** the output has to be limited to what it can supply, with the battery
covering the peaks. Two phases of 12 A are then enough, and the inductors become much smaller.

## Starter-generator bridge

| Item | Value |
|---|---|
| MOSFET | 6 x IPB068N20NM6, or the same class in a TOLL package. More in parallel only if the starter current requires it |
| Gate driver | Half-bridge driver with adjustable dead time, for example 3 x UCC21540 (isolated, 4 A / 6 A, dead time in ns = 10 x resistor in kΩ). Separate on and off resistors |
| Current | A sensor in each of two phases, plus a comparator to the PWM fault input |
| Voltage | Dividers for 0 to 150 V. The present input divider (`R4`/`R3`) ends at 113 V, and the back-EMF dividers would give 10 V at 110 V |
| Control | Own FOC on the RT1064. While generating, the bridge works as a rectifier: about 4 W instead of 22 W in the diodes |

If the firmware stops, the body diodes still rectify, so the generator keeps supplying the converter.

**Starting.** With 100 V at 60000 RPM, the starter itself produces 23 V at 14000 RPM, the speed at which the old settings
switch it off. A 24 V battery cannot push current into it there. Either the starter is switched off earlier, near 10000 RPM (17 V),
or it needs a step-up converter. This has to be settled before the layout.

## Pump bridges

| Option | For | Against |
|---|---|---|
| **A. FOC chip per pump, MCF8329HS** (recommended) | Complete sensorless FOC with gate driver, dead time and overcurrent protection. 60 V. The repository already has a driver for its relative MCF8329A | Limit 2.5 kHz electrical |
| B. Own FOC on the RT1064 | Full control, one code base | Three FOC loops at once, more sensors, and a software fault stops fuel or oil |

The old settings imply 7 pole pairs and 20000 RPM, which is 2.33 kHz. The MCF8329A (1.8 kHz) would stop at about 15400 RPM. The MCF8329HS
fits, but with only 7 % margin, so the real pole count must be checked. Whether the existing driver suits the HS version is not
checked either.

MOSFETs: 60 V, 2 mΩ to 4 mΩ, gate charge below about 70 nC, for example BSC028N06NS. At each bridge at least 20 µF ceramic
and 470 µF bulk, after the fuse.

## Order of work

1. Answers to the questions at the top.
2. Schematic of the converter, checked in LTspice with load steps and load drop. Then a **separate converter test board**.
3. FOC for one pump on an evaluation board of the chip, with the real pump.
4. Starter FOC against a simulated motor on the PC, then on a bridge with a current-limited supply.
5. Only then the complete board V7.

## Sources

- [LTC7810](https://www.analog.com/en/products/ltc7810.html)
- [MCF8329A](https://www.ti.com/product/MCF8329A), [MCF8329HS](https://www.ti.com/product/MCF8329HS)
- [FD6288](https://shop.mev-elektronik.com/wp-content/uploads/FD6288.pdf), [UCC21540](https://ti.com/lit/pdf/slusde1)
- [IPB068N20NM6](https://www.mouser.com/datasheet/2/196/Infineon_IPB068N20NM6_DataSheet_v02_00_EN-3398029.pdf)
- [AGP4233](https://www.coilcraft.com/pdfs/agp4233.pdf), [VER2923](https://www.coilcraft.com/pdfs/ver2923.pdf), [SER2918H-223KL](https://uk.farnell.com/coilcraft/ser2918h-223kl/inductor-22uh-28a-pwr-15mhz/dp/2288918)
- [TJ100, PBS](https://pbs.cz:443/getmedia/3bf0621d-4146-4c90-b8d0-08a875fe6380/PBS_Turbojet-engine_TJ100_EN.pdf.aspx?ext=.pdf)
