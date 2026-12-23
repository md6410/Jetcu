# Web station

One page that shows the engine in 3D, controls it, and sets up everything, in Persian and English. It is served by the
ESP32-S3 of board V7 and needs no internet. The page is about 300 KB.

| Page | What it does |
|---|---|
| Engine | 3D cutaway with turning blades, flame, air and temperatures; start, throttle, stop, all values |
| Charts | Up to 10 minutes of any value, recording to a file |
| Vibration | Map over speed, speeds to avoid, comparison with the healthy engine, spectrum |
| Set-up | Ten steps from the preset to the healthy map, with the automatic runs |
| Settings | All 268 settings with explanations, curves to drag, import and export |
| Protocols | Choice for CAN and serial, editor for own protocols, what is on the wires now |
| Events, Station | Faults and changes with time; Wi-Fi name and password |

In the picture only exhaust and air temperature are measured, the temperatures of the parts are estimates. The blades turn
slower than in reality, shaking is exaggerated, thrust is calculated from the speed.

## Build

```bash
npm ci
npm run build
npm test
```

Needs Node 22, clang with `wasm-ld`, and Playwright with Chromium for the tests. `dist/demo.html` opens in any browser: it contains the ECU
program with a simulated engine. `dist/station.html.gz` goes into the ESP32.

## ESP32-S3

In `esp32/`, for ESP-IDF 5.3, after the page is built:

```bash
idf.py set-target esp32s3
idf.py build flash
```

It opens a Wi-Fi network `Jetcu-xxxx` with the password `jetcu-setup`; the page is at `http://192.168.4.1`. Commands and
settings stay locked until this password is changed on the Station page. Forgotten: hold the BOOT pin low for five seconds
right after power-up.

The rules between pages and ECU are in `esp32/main/bridge.c` and described in [`docs/STATION_LINK.md`](../docs/STATION_LINK.md).
**The program is built, but has not run on an ESP32 yet.** The rules are tested on the PC and with two browsers.

## Third-party parts in the page

[three.js](https://threejs.org) (MIT) and the font [Vazirmatn](https://github.com/rastikerdar/vazirmatn) (SIL Open Font License 1.1).
