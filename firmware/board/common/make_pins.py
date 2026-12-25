#!/usr/bin/env python3
"""Writes board_pins.h of a board from its pins.csv: make_pins.py <v7 or v61> [--check]. --check only compares."""
import csv, os, sys

here = os.path.dirname(os.path.abspath(__file__))
board = sys.argv[1]
source = os.path.join(here, "../../../hardware", board, "pins.csv")
target = os.path.join(here, "..", board, "board_pins.h")

# Function: (number of the function, input selection register, its value). Reference manual, chapter 11
FUNCTIONS = {
    "LPUART1_TX": (2, 0, 0), "LPUART1_RX": (2, 0, 0), "LPUART3_TX": (2, 0x53C, 1), "LPUART3_RX": (2, 0x538, 1),
    "FLEXCAN1_TX": (4, 0, 0), "FLEXCAN1_RX": (4, 0x44C, 0), "WDOG1_B": (0, 0, 0), "JTAG_TMS": (0, 0, 0), "JTAG_TCK": (0, 0, 0),
    "LPSPI1_SCK": (4, 0x4F0, 1), "LPSPI1_SDO": (4, 0x4F8, 1), "LPSPI1_SDI": (4, 0x4F4, 1),
    "LPSPI2_SCK": (4, 0x500, 0), "LPSPI2_SD0": (4, 0x508, 0), "LPSPI2_SDI": (4, 0x504, 0),
    "LPI2C1_SDA": (2, 0x4D0, 0), "LPI2C1_SCL": (2, 0x4CC, 0), "LPI2C2_SDA": (3, 0x4D8, 0), "LPI2C2_SCL": (3, 0x4D4, 0),
    "XBAR1_INOUT06": (3, 0x61C, 0), "XBAR1_INOUT07": (3, 0x620, 0), "XBAR1_INOUT08": (3, 0x624, 1), "XBAR1_INOUT09": (3, 0x628, 1),
    "XBAR1_INOUT14": (1, 0x644, 1), "XBAR1_INOUT15": (1, 0x648, 1), "XBAR1_INOUT18": (1, 0x630, 0),
}
SIDE = {"PWMA00": 0x478, "PWMA01": 0x47C, "PWMA02": 0x480, "PWMB00": 0x488, "PWMB01": 0x48C, "PWMB02": 0x490}
for f, r in SIDE.items():
    FUNCTIONS["FLEXPWM2_" + f] = (1, r, 0)
    FUNCTIONS["FLEXPWM1_" + f] = (1, r - 0x20, 0)
    FUNCTIONS["FLEXPWM3_" + f] = (1, 0, 0)
FUNCTIONS.update({"FLEXPWM4_PWMA00": (1, 0x494, 0), "FLEXPWM4_PWMB00": (1, 0, 0), "FLEXPWM4_PWMA01": (1, 0x498, 0), "FLEXPWM4_PWMB01": (1, 0, 0)})

# Outputs at power-up. The chip selects are GPIOs, because each chip has its own clock and mode
OUTPUTS = {"FUEL_VALVE": 0, "IGNITION": 0, "MAIN_SW_EN": 0, "GATE_12V_EN": 0, "GATE_10V_EN": 0, "PRECHARGE": 0, "RPM_OUT": 0, "LED": 0,
           "BK_H": 0, "BK_L": 0,             # V6.1: its converter stays off
           "ESP_EN": 1,                      # the station goes on while this processor restarts
           "CAN_STB": 1, "ADC_CS": 1, "TC_CS": 1, "RTD_CS": 1, "SPI2_CS": 1, "ICM_CS": 1}
if board == "v61":
    OUTPUTS.update({f"ST_{side}{phase}": 0 for side in "HL" for phase in "UVW"})      # until the program drives the starter
PULLS = {"ESP_TX": "JL_PIN_IN_UP", "ESP_BOOT": "JL_PIN_IN_UP", "DBG_RX": "JL_PIN_IN_UP", "CAN_RX": "JL_PIN_IN_UP", "SPI2_MISO": "JL_PIN_IN_DOWN",
         "ICM_MISO": "JL_PIN_IN_DOWN"}


def lines():
    pads, table = [], []
    for r in csv.DictReader(open(source)):
        name, function = r["signal"], r["function"]
        bank, n = r["pad"].replace("GPIO_", "").rsplit("_", 1)
        pad = f"JL_PAD_{bank}({int(n)})"
        pads.append(f"#define PIN_{name} {pad}")
        alt, daisy, select, level = "JL_PIN_GPIO", 0, 0, -1
        if name in ("SWDIO", "SWDCLK"):
            continue                         # stay as they are
        if name in OUTPUTS:
            level, config = OUTPUTS[name], "JL_PIN_OUT"
        elif function.startswith("ADC") or r["group"] == "Motor voltage":     # some have no ADC
            config = "JL_PIN_ANALOG"
        elif function == "GPIO":
            config = "JL_PIN_IN"
        else:
            alt, daisy, select = FUNCTIONS[function]
            config = "JL_PIN_OUT"
            if name.startswith("TRIP_"):
                config = "JL_PIN_IN_DOWN"    # an open joint is a trip, 2.2 kohm on the board are much stronger
            if "LPI2C" in function:
                alt, config = f"{alt} | JL_PIN_SION", "JL_PIN_OPEN_DRAIN"
        config = PULLS.get(name, config)
        table.append(f"\t{{ PIN_{name}, {alt}, {f'0x{daisy:03X}' if daisy else 0}, {select}, {level}, {config} }},")
    return pads, table


def text():
    pads, table = lines()
    return "\n".join([
        f"/* Made by make_pins.py from hardware/{board}/pins.csv. Do not edit. */",
        "#ifndef BOARD_PINS_H", "#define BOARD_PINS_H", "", '#include "mcu/rt1064/jl_rt.h"', "",
        *pads, "", "#ifdef BOARD_PIN_TABLE", "/* pad, function, input selection register and value, level (-1: no output), electrical settings */",
        "static const jl_rt_pin board_pins[] = {", *table, "};", "#endif", "", "#endif", ""])


if "--check" in sys.argv:
    if open(target).read() != text():
        sys.exit(f"board_pins.h is out of date: run firmware/board/common/make_pins.py {board}")
    print(f"{board}: board_pins.h agrees with pins.csv")
else:
    open(target, "w").write(text())
