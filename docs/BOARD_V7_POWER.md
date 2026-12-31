# Board V7: hardware selection

**A selection on paper, not a tested design.** Losses and currents are calculated, not simulated or measured. Inductor, gate driver,
amplifier and IPF067N20NM6 data was read in the datasheets. The SOP Advance MOSFETs are from product pages, with estimated switching charge. The pin assignment is in
[`BOARD_V7_PINS.md`](BOARD_V7_PINS.md), the schematic in [`BOARD_V7_SCHEMATIC.md`](BOARD_V7_SCHEMATIC.md).

## Requirements from the owner

- Generator: up to 80 V in normal use, 100 V must be allowed at the input.
- Output: 28 V at 30 A, plus the consumption of the pumps. Starting from a 28 V lead acid battery.
- One i.MX RT1064 controls everything: starter, pump, separator, converter. No motor or converter controller chips.
- FOC for the pumps and, if possible, the starter. As little heat as possible.
- As few MOSFET types and different parts as possible.
- The board must survive losing the battery at any moment. V6.1 burned its low side MOSFETs in that case.
- An ESP32-S3 with a web station, connected by CAN and by serial. On CAN the ECU behaves exactly like the factory one.

## Structure

```
                              100 V bus                        28 V bus
starter/generator <-> bridge <----+----> two-phase converter <----+----> main switch <----> battery, aircraft
                                  |      (works in both           +----> pump bridge
                                  |       directions)             +----> separator bridge
                              capacitors                          +----> 12 V, 5 V, 3.3 V, igniter, valves
```

- **Everything on the board runs from the 28 V bus:** pumps, separator, valves, processor. The battery feeds it while the engine is off, the converter
  while it runs. The "100 V bus" is only the piece between the generator and the converter. Normally it carries up to 80 V.
- **Generating:** the starter bridge rectifies, the converter steps down to 28 V.
- **Starting:** the converter high sides are held on, so the battery feeds the 100 V bus through the two inductors. This replaces a separate
  start path. The high sides need a very short pause every few milliseconds to recharge their gate supply.
- **Main switch:** four MOSFETs, two in parallel in each direction, back to back. If a converter high side fails as a short, this
  switch keeps the bus voltage away from the aircraft.

What stays outside the processor is only what a processor cannot do: gate drivers, current amplifiers, comparators and power
supplies. None of them holds a program or makes a control decision.

## MOSFETs

| Place | Part | Number |
|---|---|---|
| Starter bridge | IPF067N20NM6, 200 V, 6.7 mΩ, D2PAK with 7 pins | 6 |
| Converter | IPF067N20NM6 | 4 |
| Pump and separator bridges | TPH1R306PL, 60 V, 1.34 mΩ, SOP Advance | 12 |
| Main switch, two in parallel per direction | TPH1R306PL | 4 |
| Fuel valve, igniter | SI7469DP, P-channel, as on V6.1 (owner: works well) | 2 |

**IPF067N20NM6 in place of the IPT067N20NM6 of the earlier drafts (owner).** Electrically the same: resistance, gate charge and diode differ by a few percent, the highest thermal resistance is the same.
It has the package and the pins of the IPB044N15N5 of V6.1, so one footprint and one part serve both boards. It is a third larger and 4.4 mm high. Its longer
leads would cost 1 W to 3 W in the converter (estimate), most of which is avoided by using source pin 2 only for the gate driver, see [`BOARD_V7_LAYOUT.md`](BOARD_V7_LAYOUT.md).

**Pumps: same package, 60 V instead of 40 V.** The TPHR8504PL of V6.1 is the right size, but 40 V is too close: with the hardware limit of
33 V and 10 V of ringing it sees 43 V. The TPH1R306PL of the same family has the same package, 60 V, a slightly smaller gate charge
(91 nC instead of 103 nC), and practically the same heat:

| Loss per pump bridge at 40 kHz | 5 A RMS | 10 A | 15 A | 20 A |
|---|---|---|---|---|
| TPH1R306PL, 60 V | 1.5 W | 2.8 W | 4.3 W | 6.1 W |
| TPHR8504PL, 40 V | 1.6 W | 2.8 W | 4.2 W | 5.7 W |

The owner has confirmed the TPH1R306PL for the pumps, the separator and the main switch.

**The main switch is new.** V6.1 connects the converter output directly to the battery terminal. If a converter high side fails as a
short, up to 100 V reaches the aircraft. The switch opens in that case, together with shorting the generator.

### 150 V or 200 V on the bus?

This page has named both. The question is settled by what is left after switching spikes. When a MOSFET switches off,
the current falls at about 2.5 to 3.3 A/ns, and 10 to 15 nH of wiring turns that into 25 to 45 V on top of the bus:

| Bus | 150 V part, peak as share of its rating | 200 V part |
|---|---|---|
| 80 V, highest normal value | 70 % to 83 % | 53 % to 63 % |
| 100 V, required permanently | 83 % to 97 % | 63 % to 73 % |
| 110 V, hardware limit | 90 % to 103 % | 68 % to 78 % |

A common design rule is to stay below 80 %. **At 100 V, the 150 V part does not meet it, the 200 V part does.** 150 V would only be right
for a bus that never exceeds about 80 V. A generator cannot guarantee that: voltage rises with overspeed and when the
load is lost, and V6.1 already failed when its load side was lost.

The 200 V parts cost about 5 W more than 150 V parts at full load.

A 200 V TOLL part with 5.5 mΩ exists (iDEAL iS20M5R5S1T). Its datasheet and availability have not been checked. Beware of copies: measure the
on-resistance of a few pieces of every delivery.

## The body diode as three-phase rectifier

IPF067N20NM6 datasheet: 138 A continuous (case at 25 °C), 552 A pulsed, 0.90 V typical and 1.0 V maximum at 100 A. From its curve: about 0.8 V at 35 A
cold and 0.6 V to 0.65 V hot. 0.7 V is used below. Each diode conducts for one third of the time.

| | 35 A at the 28 V output (13 A on the 80 V bus) | 35 A on the DC bus itself |
|---|---|---|
| Average / RMS / peak per diode | 4.3 A / 7.5 A / 13 A | 11.7 A / 20 A / 35 A |
| Share of the continuous rating (average) | 3 % | 9 % |
| Heat, diodes only | 18 W, 3 W each | 49 W, 8 W each |
| Junction above case (0.5 K/W maximum) | 2 K | 4 K |
| Heat with the MOSFETs switched on, calculated without the rest of the diodes | 3 W | 22 W |

**The diode carries 35 A with a large reserve, also if the current is meant on the DC side.** What has to be solved is the heat, which is
why the MOSFET is switched on while its diode conducts. Reverse recovery hardly matters here, because the inductance of the generator
makes the current change slowly.

The bridge starts on the diodes and switches the MOSFETs on only above a minimum current, and off again before the current
reverses. In the simulation of the finished program, with hot MOSFETs and all switching times: 5.6 W in place of 22.5 W at 80 V and 17 A. If the processor stops, the diodes carry on, so the cooling must be designed for 49 W if 35 A on the DC side is
really required.

## Gate drivers

### FD6288Q for starter, pump and separator (FOC)

Checked against the datasheet (V1.6):

| Point | Datasheet | Meaning for FOC |
|---|---|---|
| Independent high and low side inputs, both active high | yes | Complementary PWM with center alignment works |
| Voltage | 250 V recommended, 275 V maximum | Ample for 100 V |
| Input level | high from 2.7 V | Fits the 3.3 V of the RT1064, with a small series resistor |
| Both inputs high | both outputs off | Protects against a firmware fault |
| Delay on / off | 300 ns / 100 ns typical | Pulses below about 0.3 µs disappear: 1 % of the period at 40 kHz. Limit the duty to about 95 % |
| Internal dead time | 100 ns to 300 ns | Set 200 ns more in the PWM unit. At 28 V and 40 kHz a total of 400 ns shifts each phase by 0.45 V, which the FOC must compensate, mainly at low speed |
| Gate current | 1.5 A / 1.8 A | Real value at the switching point is about 0.6 A on, 1.2 A off. Fine at 20 and 40 kHz, also for two MOSFETs in parallel at 20 kHz |
| Undervoltage lockout | 4.3 V | Too low. A 12 V monitor must switch all bridges off below 10 V |
| Switch node | not below -4 V | Short, wide connections |
| Current measurement, fault output | none | Shunts, amplifiers and comparators are needed on the board |

**Suitable for FOC**, with the monitor, the dead time compensation, small gate resistors with a turn-off diode, and 200 V bootstrap diodes
(V6.1: 100 V). How the internal and programmed dead time add up is concluded from the delays, and has to be confirmed with an oscilloscope.

### UCC21540 for the converter

The converter switches hard at 80 kHz, where the gate current decides the heat. Two pieces, one per phase:

| Driver, with IPF067N20NM6 at 40 A output | 80 V | 100 V |
|---|---|---|
| FD6288Q | 22 W | 25 W |
| **UCC21540** | **17 W to 19 W** | **19 W to 21 W** |

It also blocks below about 8 V by itself, has a delay of only 33 ns, and sets the dead time with a resistor (10 kΩ per 100 ns), even if
the firmware is wrong. Start with 200 ns, 10 Ω for switching on ([why](RINGING_AND_PROTECTION.md)) and 1 Ω for switching off, then tune by measurement.

## Frequencies

All are multiples of 20 kHz, so that current is measured at quiet moments.

| Stage | PWM | Why |
|---|---|---|
| Converter | 80 kHz per phase, shifted by half a period | MOSFET loss at 80 V: 16 W at 60 kHz, 18 W at 80 kHz, 21 W at 100 kHz. At 60 kHz the peak current comes close to the limit of the inductor. It is a software setting, so 60 kHz can be tried on the test board |
| Pump, separator | 40 kHz | The old settings imply up to 2.33 kHz electrical (20000 RPM, 7 pole pairs). 20 kHz would be too coarse |
| Starter, starting | 20 kHz | Lowest switching loss at high current |
| Starter, generating | no PWM, once per electrical turn | Lowest loss |

V6.1 ran its motors at 96 kHz, which only produced heat.

## Inductors, capacitors and measurement

| Item | Choice |
|---|---|
| Inductors | 2 x Coilcraft AGP4233-223ME, 22 µH, 2.95 mΩ, 32.8 A. At 100 V and 40 A: ripple 12 A, peak 26 A. Current limit 29 A per phase |
| 100 V bus | At least 30 µF ceramic or film (effective at 100 V, rated 200 V) next to the MOSFETs, plus 2 x 220 µF, 160 V. Ripple current 10 A RMS |
| 28 V bus | At least 2000 µF low-ESR plus 100 µF ceramic, 50 V. V6.1 had about 50 µF |
| Each pump bridge | At least 20 µF ceramic plus 470 µF, 50 V, after the fuse |
| Current sensors | Low side shunts in all three phases of every motor, INA241A2, see [`BOARD_V7_PINS.md`](BOARD_V7_PINS.md) |
| Bus divider | 100 kΩ / 2.2 kΩ, which reaches 153 V |
| Auxiliary supplies | 3 x TPSM63603, the module of V6.1, fed from the 28 V bus. Input limited below 40 V by 2.2 Ω and a SMDJ30A |

## Protection without software

Comparators act on the PWM fault inputs of the RT1064, which switch the outputs off without any code running. Four quad comparator chips of one
type are needed, see [`BOARD_V7_PINS.md`](BOARD_V7_PINS.md).

| Event | Reaction |
|---|---|
| Overcurrent in a motor or converter phase | That stage off within about 1 µs |
| Reverse current in the converter while generating | Low side off, so the battery is never pumped into the 100 V bus |
| 100 V bus above 110 V | Converter off in hardware. Generator shorted by the three low sides, by the converter's interrupt within 50 µs. The bus rises by about 1 V in that time |
| 28 V bus above 33 V | Same, and main switch open |
| 12 V gate supply below 10 V | All bridges off, before the gate voltage gets too low |
| Processor stops | Watchdog reset. Pull-down resistors hold every gate off |

Shorting the generator only works if the MOSFETs can carry its short-circuit current. That must be measured first.

### Losing the battery

The converter then supplies the board alone:

1. The 2000 µF absorb the energy of the inductors. The calculated rise is about 1 V.
2. Current is only allowed towards the output, so the low side cannot discharge the bus or pump energy back.
3. The auxiliary supplies run from the 28 V bus, so gate supply and processor stay alive.
4. If the generator is not running, the 28 V bus falls and all bridges switch off cleanly.

**Acceptance test:** disconnect the battery 100 times at full load, at no load and during a start, without damage.

## ESP32-S3

- Module ESP32-S3-WROOM-1 (N16R2, rated to 85 °C) with its own CAN transceiver on the ECU's CAN bus, and a serial line to the RT1064.
- It uses the same CAN messages as any other controller, so it can also be connected to a factory ECU.
- Its program can be updated over Wi-Fi while the engine is off. A program that does not start is replaced by the one before.
- The engine never depends on it. If the ESP32 stops, the RT1064 continues or shuts down by its own rules.
- The present firmware contains a CANaerospace-style register and message table. Whether it matches the factory ECU is not confirmed.
  Its bit rate, 50 kbit/s in the code, also needs to be checked.

## Limits

| Part | Normal | Hardware limit | Rating of the parts |
|---|---|---|---|
| 100 V bus | up to 100 V | 110 V | 200 V MOSFETs, 160 V capacitors |
| 28 V bus | 28 V | 33 V | 60 V MOSFETs, 50 V capacitors |
| Converter output | 36 A total (30 A plus pumps), limited by the program | 29 A peak per phase | Inductor 32.8 A, peak 26 A in use |
| Starter | 40 A | about 67 A peak | 137 A at 25 °C case, 97 A at 100 °C |
| Rectifier | 15 A at 80 V for 40 A output | | 137 A continuous |
| Pump, separator | up to 20 A RMS each | about 33 A peak | Fuses 3 x 7 A per bridge, as on V6.1 |
| Fuel valve, igniter | | | Fuse 7 A each |

## Heat and cooling

Whole board, with both pump motors at 5 A RMS, MOSFETs switched on while rectifying, 3 W for supplies. Core loss of the inductors is
not included. Expect 30 % uncertainty.

**Since draft 8 add about 6 W at 80 V and 8 W at 100 V** (estimate from the simulation): the slower gates of the converter take about 2 W more in each high side MOSFET, the damping resistors about
1 W each at 80 V. The table and the driver comparison above were calculated with 3 Ω.

| Total output (load plus pumps) | 50 V bus | 80 V bus | 100 V bus | Hottest MOSFET at 80 V |
|---|---|---|---|---|
| 5 A | 9 W | 10 W | 12 W | 1.9 W |
| 10 A | 10 W | 12 W | 13 W | 2.1 W |
| 15 A | 13 W | 14 W | 16 W | 2.7 W |
| 20 A | 16 W | 17 W | 19 W | 3.4 W |
| 25 A | 20 W | 21 W | 22 W | 4.1 W |
| 30 A | 24 W | 25 W | 26 W | 4.9 W |
| 35 A | 30 W | 29 W | 31 W | 5.6 W |
| 40 A | 36 W | 34 W | 36 W | 6.5 W |

If the rectifier has to work on its diodes alone, add 16 W at 80 V and 23 W at 50 V (40 A output).

Cooling needed, for 50 °C surrounding air, a board of about 146 x 108 mm like V6.1, and a housing of about 160 x 120 x 40 mm:

| Total output | Heat | Cooling |
|---|---|---|
| up to 10 A | up to 12 W | None, if the board hangs in free air. Board about 40 °C above air |
| 10 A to 25 A | 12 W to 21 W | MOSFETs and inductors on a closed aluminium housing. Housing about 35 °C above air |
| 25 A to 40 A | 21 W to 36 W | The same housing with fins, or with moving air (about 5 m/s: 20 °C above air) |

In a closed plastic box there is no safe level: even 5 A needs a metal path to the outside. In hotter air the limits fall.

During a start at 40 A the starter bridge produces about 33 W and the path through the converter about 13 W. For 30 seconds that warms
300 g of aluminium by about 5 °C, so it needs nothing extra.

The firmware measures the temperature at the converter and starter MOSFETs, reduces the current from 95 °C, and stops the converter at 110 °C.

### Cooling with oil

Not recommended for this board:

- **Engine oil is not cold.** It takes heat from the bearings and may be hotter than the electronics should become. The MOSFETs could live with that, the
  electrolytic capacitors and the processor much less.
- **It flows only while the pump runs.** After a stop, heat from the engine soaks back without any flow.
- **A leak or a pressure loss becomes an engine problem,** for only 35 W that air removes easily.
- **Filling the housing with oil** spreads heat well, but adds weight, seals and expansion, makes repair difficult, and the heat still has to
  leave through the housing.

If the ECU must sit in a hot, closed bay without air, a plate cooled by the fuel supply is the better liquid solution, because fuel is normally
colder. It needs a separate sealed plate outside the electronics housing.

## Limits to keep in mind

- **Generator power.** The board is designed for 30 A at 28 V plus pumps, about 1.2 kW from the generator. If the generator
  cannot deliver that, its voltage falls, and the converter must then reduce the current by itself.
- **Starting.** At 80 V for 60000 RPM, the starter produces 19 V at 14000 RPM. That is within reach of a 28 V battery.
- **One processor for everything** means that a firmware fault stops the pumps too. The protection above keeps it from burning the
  board, not the engine from stopping.

## Still to be measured on the parts at hand

| Part | Measure |
|---|---|
| Starter | Resistance between two wires, voltage and frequency between two wires at a known speed, inductance |
| Pump, separator | The same, plus current at working pressure |
| Igniter, valves | Voltage and current |

## Sources

- MOSFETs: [IPF067N20NM6](https://www.infineon.com/assets/row/public/documents/24/49/infineon-ipf067n20nm6-datasheet-en.pdf) datasheet Rev. 2.1, Infineon;
  [TPH1R306PL](https://toshiba.semicon-storage.com/us/semiconductor/product/mosfets/12v-300v-mosfets/detail.TPH1R306PL.html) datasheet Rev. 4.0.A, [iS20M5R5S1T](https://idealsemi.com/industry-lowest-rdson-200v-mosfets-in-multiple-standard-power-packages-available-from-ideal-semiconductor/)
- [UCC21540](https://www.ti.com/lit/gpn/ucc21540), [AGP4233](https://www.coilcraft.com/pdfs/agp4233.pdf), [INA241A](https://www.ti.com/lit/gpn/ina241a), [FD6288](https://shop.mev-elektronik.com/wp-content/uploads/FD6288.pdf)
