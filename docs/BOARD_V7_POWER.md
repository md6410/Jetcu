# Board V7: hardware selection

**A selection on paper, not a tested design.** Losses and currents are calculated, not simulated or measured. MOSFET, inductor,
gate driver and amplifier data was read in the datasheets. The pin assignment of the RT1064 is the next step and can still
change details.

## Requirements from the owner

- Generator: up to 80 V in normal use, 100 V must be allowed at the input.
- Output: 28 V at 30 A, plus the consumption of the pumps. Starting from a 28 V battery.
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

- **Generating:** the starter bridge rectifies, the converter steps down to 28 V.
- **Starting:** the converter high sides are held on, so the battery feeds the 100 V bus through the two inductors. This replaces a separate
  start path. The high sides need a very short pause every few milliseconds to recharge their gate supply.
- **Main switch:** four MOSFETs, two in parallel in each direction, back to back. If a converter high side fails as a short, this switch keeps 80 V away from the
  aircraft.

What stays outside the processor is only what a processor cannot do: gate drivers, current amplifiers, comparators and power
supplies. None of them holds a program or makes a control decision.

## MOSFETs: 200 V on the 100 V bus, 150 V on the 28 V bus

| Place | Part | Number |
|---|---|---|
| Starter bridge | **IPT067N20NM6**, 200 V, 6.7 mΩ | 6, with pads for 12 |
| Converter | **IPT067N20NM6** | 4 |
| Pump and separator bridges | **IPT025N15NM6**, 150 V, 2.5 mΩ | 12 |
| Main switch, two in parallel per direction | **IPT025N15NM6** | 4 |

Two part numbers, one TOLL footprint.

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
load is lost, which is exactly how V6.1 failed.

The price is heat. Estimated MOSFET loss at 80 V and 40 A output, with both pump motors at 10 A RMS:

| Choice | Converter | Rectifier | Two pump bridges | Main switch | Total |
|---|---|---|---|---|---|
| **200 V on the bus, 150 V on 28 V** | 18 W | 4 W | 8 W | 3 W | **33 W** |
| 200 V part everywhere, one type | 18 W | 4 W | 11 W | 7 W | 40 W |
| 150 V part everywhere, not enough margin at 100 V | 14 W | 1 W | 8 W | 3 W | 26 W |

One single type is possible and costs about 7 W. The 150 V part on the 28 V side is far above what it needs, so the pump
bridges survive if a converter high side fails as a short.

### Starter bridge during the start

| Current | 6 MOSFETs | 12 MOSFETs, two in parallel |
|---|---|---|
| 60 A | 70 W | 41 W |
| 100 A | 189 W | 104 W |
| 150 A | 418 W | 223 W |

This lasts for seconds only. Up to about 60 A, 6 pieces are enough. Above that, fit 12. The starter current has to be measured first.

A 200 V TOLL part with 5.5 mΩ exists (iDEAL iS20M5R5S1T). Its datasheet and availability have not been checked. Beware of copies: measure the
on-resistance of a few pieces of every delivery.

## The body diode as three-phase rectifier

IPT067N20NM6 datasheet: 137 A continuous (case at 25 °C), 548 A pulsed, 0.91 V typical and 1.0 V maximum at 126 A. From its curve: about 0.8 V at 35 A
cold and 0.6 V to 0.65 V hot. 0.7 V is used below. Each diode conducts for one third of the time.

| | 35 A at the 28 V output (13 A on the 80 V bus) | 35 A on the DC bus itself |
|---|---|---|
| Average / RMS / peak per diode | 4.3 A / 7.5 A / 13 A | 11.7 A / 20 A / 35 A |
| Share of the continuous rating (average) | 3 % | 9 % |
| Heat, diodes only | 18 W, 3 W each | 49 W, 8 W each |
| Junction above case (0.5 K/W maximum) | 2 K | 4 K |
| Heat with the MOSFETs switched on, typical | 3 W | 22 W (11 W with 12 pieces) |

**The diode carries 35 A with a large reserve, also if the current is meant on the DC side.** What has to be solved is the heat, which is
why the MOSFET is switched on while its diode conducts. Reverse recovery hardly matters here, because the inductance of the generator
makes the current change slowly.

The bridge starts on the diodes and switches the MOSFETs on only above a minimum current, and off again before the current
reverses. If the processor stops, the diodes carry on, so the cooling must be designed for 49 W if 35 A on the DC side is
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

| Driver, with IPT067N20NM6 at 40 A output | 80 V | 100 V |
|---|---|---|
| FD6288Q | 22 W | 25 W |
| **UCC21540** | **17 W to 19 W** | **19 W to 21 W** |

It also blocks below about 8 V by itself, has a delay of only 33 ns, and sets the dead time with a resistor (10 kΩ per 100 ns), even if
the firmware is wrong. Start with 200 ns, about 3 Ω for switching on and 1 Ω for switching off, then tune by measurement.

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
| Inductors | 2 x Coilcraft AGP4233-223ME, 22 µH, 2.95 mΩ, 32.8 A. At 100 V and 40 A: ripple 12 A, peak 26 A. Current limit 30 A per phase |
| 100 V bus | At least 30 µF ceramic or film (effective at 100 V, rated 200 V) next to the MOSFETs, plus 2 x 220 µF, 160 V. Ripple current 10 A RMS |
| 28 V bus | At least 2000 µF low-ESR plus 100 µF ceramic, 50 V. V6.1 had about 50 µF |
| Each pump bridge | At least 20 µF ceramic plus 470 µF, 50 V, after the fuse |
| Converter current | 0.5 mΩ per phase on the 28 V side, INA241A |
| Motor currents | Low side shunts, two or three phases per motor |
| Bus divider | 100 kΩ / 2.2 kΩ, which reaches 153 V |
| Auxiliary supplies | Input rating at least 60 V. The TPSM63603 of V6.1 takes 36 V |

## Protection without software

Comparators act on the PWM fault inputs of the RT1064, which switch the outputs off without the processor. The four built-in
comparators are not enough for all of these, so two simple comparator chips are added.

| Event | Reaction |
|---|---|
| Overcurrent in a motor or converter phase | That stage off within about 1 µs |
| Reverse current in the converter while generating | Low side off, so the battery is never pumped into the 100 V bus |
| 100 V bus above 110 V | Converter off, generator shorted by the three low sides |
| 28 V bus above 36 V | Same, and main switch open |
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

- Module ESP32-S3-WROOM-1 (N16R8) with its own CAN transceiver on the ECU's CAN bus, and a serial line to the RT1064.
- It uses the same CAN messages as any other controller, so it can also be connected to a factory ECU.
- The engine never depends on it. If the ESP32 stops, the RT1064 continues or shuts down by its own rules.
- The present firmware contains a CANaerospace-style register and message table. Whether it matches the factory ECU is not confirmed.
  Its bit rate, 50 kbit/s in the code, also needs to be checked.

## Expected heat

About 40 W at 80 V and 40 A: MOSFETs 33 W, inductors 3 W plus core loss, the rest supplies and shunts. The MOSFETs need a heat path
through the board to the aluminium housing.

These numbers replace the earlier ones on this page, which assumed the full rated gate current of the driver and were therefore too low.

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

- MOSFETs: IPT067N20NM6 datasheet Rev. 2.1 and [IPT025N15NM6](https://www.infineon.com/ja/part/IPT025N15NM6) datasheet Rev. 2.0, Infineon;
  [iS20M5R5S1T](https://idealsemi.com/industry-lowest-rdson-200v-mosfets-in-multiple-standard-power-packages-available-from-ideal-semiconductor/)
- [UCC21540](https://www.ti.com/lit/gpn/ucc21540), [AGP4233](https://www.coilcraft.com/pdfs/agp4233.pdf), [INA241A](https://www.ti.com/lit/gpn/ina241a), [FD6288](https://shop.mev-elektronik.com/wp-content/uploads/FD6288.pdf)
