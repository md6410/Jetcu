# Jetcu

An engine control unit (ECU) for small turbojet engines, meant to become open source once it works.

The design target is the PBS TJ100. It is one of the more demanding small engines to control, because it has a
starter-generator, a fuel pump and an oil separator, each with its own motor or power stage. An ECU that can run it
should also run simpler engines, with the parts they do not have switched off.

> **Not ready to run an engine.** The V6.1 firmware cannot start one, the new software has only run on a simulated board and against a simulated engine, and the V6.1 board has faults that can
> destroy it. Read [`docs/REVIEW.md`](docs/REVIEW.md) before applying power, and do not connect fuel.

## What the board does (V6.1)

| Block | Parts |
|---|---|
| Processor | NXP i.MX RT1064 (Cortex-M7), internal flash, RTX5 |
| Starter-generator inverter | 3 half bridges, IPB044N15N5 (150 V), FD6288Q driver |
| Fuel pump and oil separator inverters | 3 half bridges each, TPHR8504PL (40 V), FD6288Q driver, 10 mΩ shunt |
| Generator to 28 V converter | Synchronous buck, 2 + 2 IPB044N15N5, FD6288Q driver |
| Sensors | EGT and inlet temperature amplifier (AD8552), ACS37800 output current, ICM-42688-P |
| Outputs | Fuel valve and igniter (high side switches), CAN (TCAN1462), RPM output |

## Folders

| Folder | What it is |
|---|---|
| `firmware/Keil/` | Keil project `FramwareV1.0.uvprojx`, targets `EVK_RT1064` (the board) and `ARD RT1024` |
| `firmware/SheredLib/` | Shared code (PID, filters, CRC). The project refers to it as `..\SheredLib`, so keep the two side by side |
| `firmware/lib/` | [Library](firmware/lib/README.md) for other projects too: motor control (FOC and ESC), protocols, settings, vibration |
| `firmware/core/` | [Engine logic](firmware/core/README.md): start, cooling, limits, faults, fuel |
| `firmware/app/` | [ECU program](firmware/app/README.md) without hardware access, and a simulated engine |
| `firmware/board/v61/` | [Program for the present board V6.1](firmware/board/v61/README.md): pumps with one shunt, sensors, station. New, the old one is in `firmware/Keil/` |
| `firmware/board/common/` | What the programs of all boards share |
| `firmware/board/v7/` | [Program for board V7](firmware/board/v7/README.md): pins, power, motors, sensors. Makefile, and Keil project `keil/jetcu_v7.uvprojx` |
| `station/` | [Web station](station/README.md) for the ESP32-S3 |
| `tests/` | `run_host_tests.sh`, `run_station_tests.sh`, `run_target_tests.sh`, `run_board_tests.sh`: the finished program on a simulated board, `run_esp32_tests.sh`: the station program in an emulator, and `run_keil_tests.sh`: the Keil project without Keil |
| `hardware/v61/`, `hardware/v7/` | Pins used by the programs; for V7 also the KiCad schematic, PDF and parts list |
| `hardware/JetcuV6.1/` | Altium project: schematics and PCB |
| `hardware/netlist/` | Parts and nets as text, made by `tools/altium_extract.py`, readable without Altium |
| `docs/DECISIONS.md` | **What was decided and why, and the open questions** |
| `docs/REVIEW.md` | Review of the firmware and hardware, by severity |
| `docs/MOSFET_FAILURES.md` | Why the MOSFETs fail, and the order of repair |
| `docs/BOARD_V61_BRINGUP.md` | **Next: the present board first.** Which V7 parts fit, what to change on it, order of the tests |
| `docs/BOARD_V7_POWER.md` | Hardware selection for the next board |
| `docs/BOARD_V7_PINS.md` | Pin assignment of the next board. Master list in `hardware/v7/` |
| `docs/BOARD_V7_SCHEMATIC.md` | Schematic of the next board, draft 9. Altium project, KiCad files and PDF in `hardware/v7/` |
| `docs/BOARD_V7_REVIEW.md` | Review of that schematic: voltages, faults, noise, temperature |
| `docs/RINGING_AND_PROTECTION.md` | Frequencies, filters, ringing and protection of both boards, simulated |
| `docs/BOARD_V7_LAYOUT.md` | Rules for drawing its PCB |
| `docs/BENCH_TEST.md` | **Bench test: from the empty board to the engine, step by step** |
| `docs/bench_checklist.html` | The same for V7 as a page in Persian with fields for the measured values. Download it and open it in a browser |
| `docs/STATION_LINK.md` | Messages between ECU and web station |
| `docs/ROADMAP.md` | The proposed order of work |
| `Frameware.rar`, `JetcuV6.1.rar` | The original archives, unchanged |

`firmware/` holds the ECU code only. The archive also contains drivers from an earlier autopilot project (GPS, INS,
camera, magnetometer and others), LPC1768 and LPC4078 support, the CANopen example and build output. The last
successful build used none of them.

## Building

New program for board V6.1: [`firmware/board/v61/README.md`](firmware/board/v61/README.md). Board V7: [`firmware/board/v7/README.md`](firmware/board/v7/README.md). The old program of board V6.1:

Open `firmware/Keil/FramwareV1.0.uvprojx` in Keil µVision 5 and select `EVK_RT1064`. The last recorded build used
MDK 5.40 with Arm Compiler 6.22 and these packs:

- `ARM.CMSIS` 6.2.0
- `ARM.CMSIS-RTX` 5.9.0
- `NXP.MIMXRT1064_DFP` 25.06.00
- `Keil.iMXRT1064_MWP` 1.6.0

The project has not been rebuilt since it was moved into this layout. All 50 project files that build depended on
are present.

## License

Not chosen yet. Until a license is added, nobody else has permission to reuse this code or hardware.
