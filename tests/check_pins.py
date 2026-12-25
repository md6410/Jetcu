#!/usr/bin/env python3
"""Checks hardware/v7/pins.csv and hardware/v61/pins.csv against the RT1064 pad list, and the one of V6.1 against the
netlist of the board. Prints every problem and exits 1 if there is one."""
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
HARDWARE = os.path.join(HERE, "..", "hardware")

# ADC channel of each analog pad. NXP reference manual; the channels used on V6.1 agree with its netlist.
ADC = {}
for i in range(4):
    ADC["GPIO_AD_B0_%d" % (12 + i)] = "ADC1_IN%d" % (i + 1)
    ADC["GPIO_AD_B1_%d" % (12 + i)] = "ADC2_IN%d" % (i + 1)
for i in range(12):
    ADC["GPIO_AD_B1_%02d" % i] = "ADC12_IN%d" % ((i + 5) % 16)

BOOT = {"GPIO_B0_%02d" % i for i in range(4, 16)} | {"GPIO_AD_B0_04", "GPIO_AD_B0_05"}


def read(*name):
    with open(os.path.join(HARDWARE, *name), newline="") as f:
        return list(csv.DictReader(f))


def check(pins, pads, v7=True):
    ref = {p["ball"]: p for p in pads}
    err = []
    seen_ball, seen_sig, seen_fn = {}, set(), {}
    for p in pins:
        s, b, f = p["signal"], p["ball"], p["function"]
        if b not in ref:
            err.append("%s: ball %s is not an I/O pad" % (s, b))
            continue
        pad = ref[b]["pad"]
        if pad != p["pad"]:
            err.append("%s: ball %s is %s, not %s" % (s, b, pad, p["pad"]))
        if b in seen_ball:
            err.append("%s: ball %s already used by %s" % (s, b, seen_ball[b]))
        seen_ball[b] = s
        if s in seen_sig:
            err.append("%s: signal listed twice" % s)
        seen_sig.add(s)
        if v7 and pad in BOOT:
            err.append("%s: %s is a boot pin" % (s, pad))
        if f == "GPIO":
            continue
        if f in seen_fn:
            err.append("%s: function %s already used by %s" % (s, f, seen_fn[f]))
        seen_fn[f] = s
        if f.startswith("ADC"):
            if ADC.get(pad) != f:
                err.append("%s: %s has %s, not %s" % (s, pad, ADC.get(pad), f))
        elif f not in ref[b]["mux_functions"].split():
            err.append("%s: %s cannot be %s" % (s, pad, f))
    if not v7:
        return err
    fn = {p["signal"]: p["function"] for p in pins}
    # Any two phases of a motor must be measurable at the same moment, one on each converter.
    for m in ("ST", "FP", "SP"):
        name = lambda x: ("ST_I%s" % x) if m == "ST" else "%s_ADC_%s" % (m, x)
        on = [("1" in fn.get(name(x), "").split("_")[0], "2" in fn.get(name(x), "").split("_")[0]) for x in "UVW"]
        for a, b in ((0, 1), (1, 2), (0, 2)):
            if not ((on[a][0] and on[b][1]) or (on[a][1] and on[b][0])):
                err.append("%s: phases %s and %s cannot be sampled together" % (m, "UVW"[a], "UVW"[b]))
    # High and low side of a half bridge must be A and B of one PWM submodule, or there is no hardware dead time.
    pairs = [("%s_H%s" % (m, x), "%s_L%s" % (m, x)) for m in ("ST", "FP", "SP") for x in "UVW"] + [("BK_H1", "BK_L1"), ("BK_H2", "BK_L2")]
    for h, l in pairs:
        if "PWMA" not in fn.get(h, "") or fn.get(h, "").replace("PWMA", "PWMB") != fn.get(l):
            err.append("%s and %s are not a complementary pair" % (h, l))
    return err


def check_netlist(pins, nets):
    """The board V6.1 is made: what the list says has to be what is connected"""
    at, err = {}, []
    for n in nets:
        for pad in n["pads"].split():
            if pad.startswith("U_Mcu/IC3#1."):
                at[pad.split(".")[-1]] = n["net"]
    if len(at) < 150:
        err.append("the processor is not in the netlist")
    for p in pins:
        if at.get(p["ball"]) != p["net"]:
            err.append("%s: ball %s is connected to %s, not %s" % (p["signal"], p["ball"], at.get(p["ball"]), p["net"]))
    return err


if __name__ == "__main__":
    pads, total = read("v7", "rt1064_pads.csv"), 0
    for board in ("v7", "v61"):
        pins = read(board, "pins.csv")
        errors = check(pins, pads, board == "v7")
        if board == "v61":
            errors += check_netlist(pins, read("netlist", "nets.csv"))
        for e in errors:
            print("ERROR", board, e)
        print("board %s: %d signals, %d pads, %d problems" % (board, len(pins), len(pads), len(errors)))
        total += len(errors)
    sys.exit(1 if total else 0)
