#!/usr/bin/env python3
"""Worst-case limits of board V7, calculated from the values that are really in the schematic.

Part data comes from the datasheets named in docs/BOARD_V7_REVIEW.md. Resistors: 1 % plus 0.6 % for temperature.
Prints every quantity with its worst values and what it has to stay between.
"""
import csv
import itertools
import os
import re
import sys

V7 = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "hardware", "v7")
RT = 0.016       # resistor tolerance
OFF = 0.009      # LMV339 offset, V
INF = float("inf")


def number(s):
    m = re.match(r"([\d.]+)([munpkMR]?)", s)
    return float(m[1]) * {"": 1, "R": 1, "k": 1e3, "M": 1e6, "m": 1e-3, "u": 1e-6, "n": 1e-9, "p": 1e-12}[m[2]]


class Board:
    def __init__(self, nets=None, value=None):
        if nets is None:
            nets, value = {}, {}
            for r in csv.DictReader(open(os.path.join(V7, "kicad", "intended_nets.csv"), newline="")):
                nets.setdefault(r["part"], {})[r["pin"]] = r["net"]
            for r in csv.DictReader(open(os.path.join(V7, "bom.csv"), newline="")):
                for p in r["parts"].split():
                    value[p] = "" if r["note"] == "not fitted" else r["value"]
        self.nets, self.value = nets, value

    def between(self, kind, a, b):
        l = [number(self.value[p]) for p, n in self.nets.items() if re.fullmatch(kind + r"\d+", p) and set(n.values()) == {a, b} and self.value[p]]
        if not l:
            raise KeyError("no %s between %s and %s" % (kind, a, b))
        return l

    def r(self, a, b):
        return 1 / sum(1 / x for x in self.between("R", a, b))

    def c(self, a, b="GND"):
        return sum(self.between("C", a, b))


def corners(f, *ranges):
    v = [f(*x) for x in itertools.product(*ranges)]
    return min(v), max(v)


def pm(x, t=RT):
    return x * (1 - t), x * (1 + t)


def check(b, show=print):
    bad = []

    def test(name, lo, hi, least, most, unit="V", why=""):
        ok = least <= lo and hi <= most
        want = " to ".join("" if abs(x) == INF else "%g" % x for x in (least, most))
        show("%s %-58s %8.3g to %-8.3g %-3s must be %s%s" % ("  " if ok else "!!", name, lo, hi, unit, want, "  (%s)" % why if why else ""))
        if not ok:
            bad.append(name)

    # Supplies: reference 1.0 V +-1.2 % with load, line and temperature
    rail = {}
    for net, fb, lo, hi in (("+3V3", "B3_FB", 3.2, 3.45), ("+5V", "B5_FB", 4.75, 5.25), ("+12V", "B12_FB", 11.4, 12.7)):
        rail[net] = corners(lambda v, a, c: v * (1 + a / c), pm(1, 0.012), pm(b.r(net, fb)), pm(b.r(fb, "GND")))
        test("Supply " + net, *rail[net], lo, hi, why="RT1064 up to 3.6 V, CAN 4.5 to 5.5 V, gates 10 to 20 V")
    v33 = rail["+3V3"]
    lim = {}
    for n in ("LIM_ST", "LIM_FP", "LIM_BK", "LIM_REV", "LIM_V"):
        lim[n] = corners(lambda a, c: c / (a + c), pm(b.r("+3V3A", n)), pm(b.r(n, "GND")))

    # Current trips. The amplifier is only sure to reach its supply minus 0.2 V.
    for n, m, use, most in (("LIM_ST", "ST", 58, 82), ("LIM_FP", "FP", 28, 41), ("LIM_FP", "SP", 28, 41)):
        shunt = b.r(m + "U_SRC", "GND")
        test("%s: comparator limit below the reach of the amplifier" % m, lim[n][0] * v33[1] + OFF - (v33[1] - 0.2), lim[n][1] * v33[0] + OFF - (v33[0] - 0.2), -INF, -0.03)
        test("%s: trip current" % m, *corners(lambda f, v, s, o: ((f - 0.5) * v + o) / (20 * s), lim[n], v33, pm(shunt), (-OFF, OFF)), use, most, "A")
        # Phase touching the engine: sensor TMCS1123B1A in the supply of the bridge. IOC = 2.5 VOC / 25 mV/A, +-10 % over temperature,
        # its threshold input loads the divider with 120 k. The ringing between the capacitors reaches 110 A and 44 A at the highest phase current.
        n2, ring, pulse = m + "_GLIM", 110 if m == "ST" else 45, 160 if m == "ST" else 80
        low = 1 / (1 / b.r(n2, "GND") + 1 / 120e3)
        test("%s: trip current of the supply, phase to ground" % m, *corners(lambda a, c, v, e: 100 * v * c / (a + c) * e, pm(b.r("+3V3A", n2)), pm(low), v33, (0.9, 1.1)), ring, pulse, "A",
             "above the ringing, far below the MOSFET pulse current")
        test("%s: trip threshold voltage of the supply sensor" % m, *corners(lambda a, c, v: v * c / (a + c), pm(b.r("+3V3A", n2)), pm(low), v33), 0.3, 3, "V")
        amps = 40 if m == "ST" else 20
        test("%s: heat of the supply sensor at %d A" % (m, amps), 0, amps ** 2 * 0.0007 * 1.3, 0, 1.6, "W", "44 A RMS at 125 C")
        test("%s: shunt heat at %d A RMS" % (m, amps), 0, amps ** 2 * shunt, 0, 2, "W", "2512 metal, 3 W")
    # Phase voltages for ESC mode. 12 bit, and the filter must settle between the end of one sample and the next motor
    for m, top_, full, name in (("ST", 100, 133, "Starter"), ("FP", 33, 47, "Pump"), ("SP", 33, 47, "Separator")):
        for ph in "UVW":
            n, v = "%s_V%s" % (m, ph), "%s_%s" % (m, ph)
            high = b.r(v, "." + n + "_M") + b.r("." + n + "_M", n) if m == "ST" else b.r(v, n)
            low = b.r(n, "GND")
            k = corners(lambda a, c: c / (a + c), pm(high), pm(low))
            if ph == "U":
                test("%s: end of the phase voltage range" % name, v33[0] / k[1], v33[1] / k[0], full, 1.35 * full)
                test("%s: phase voltage at %d V, part of the range" % (name, top_), 0.5 * top_ * k[0] / v33[1], 0.5 * top_ * k[1] / v33[0], 0.2, 0.9, "", "half the supply, where the zero crossing is")
            tau = high * low / (high + low) * b.c(n) * 1.1
            test("%s %s: phase voltage settles to 0.5 %%" % (name, ph), 5.3 * tau * 1e6, 5.3 * tau * 1e6, 0, 2.5, "us", "ESC on-time")
        if m == "ST":
            continue
        # Resistors choose what the processor sees: exactly one of the two may be fitted for each phase, the same for all three
        fitted = []
        for ph in "UVW":
            pin = "%s_ADC_%s" % (m, ph)
            fitted.append("".join(k for k in "IV" if any(set(net.values()) == {"%s_%s%s" % (m, k, ph), pin} and b.value[p] for p, net in b.nets.items())))
        test("%s: fitted for %s" % (name, {"III": "FOC", "VVV": "ESC"}.get("".join(fitted), "?? " + "/".join(fitted))), len(fitted), len("".join(fitted)), 3, 3, "R")
        if "".join(fitted) not in ("III", "VVV"):
            bad.append(name + ": resistors for FOC and ESC")
        # Mean of the three amplifiers for ESC
        res = [b.r("%s_I%s_A" % (m, ph), m + "_ISUM") for ph in "UVW"]
        tau = 1 / sum(1 / x for x in res) * b.c(m + "_ISUM") * 1.1
        test("%s: ESC current settles to 0.5 %%" % name, 5.3 * tau * 1e6, 5.3 * tau * 1e6, 0, 2.5, "us", "ESC on-time")
        test("%s: ESC current, one step" % name, 0, 3 * v33[1] / 4096 / (20 * b.r(m + "U_SRC", "GND")) * 1e3, 0, 100, "mA")
        test("%s: load of one amplifier by the other two" % name, 0, v33[1] / 2 / (min(res) * 1.5) * 1e3, 0, 2, "mA")
    s = b.r("BK1_L", "V28")
    test("Converter: trip current per phase", *corners(lambda f, v, s, o: ((f - 0.5) * v + o) / (20 * s), lim["LIM_BK"], v33, pm(s), (-OFF, OFF)), 26.5, 33, "A", "peak in use 26 A, inductor 32.8 A")
    test("Converter: reverse current trip", *corners(lambda f, v, s, o: ((f - 0.5) * v + o) / (20 * s), lim["LIM_REV"], v33, pm(s), (-OFF, OFF)), -8, -2.5, "A")

    # Damping at the switching nodes: the resistor takes C V^2 f
    for n, volt, khz, most in (("BK1_SW", 100, 80, 2), ("BK2_SW", 100, 80, 2), ("FP_U", 33, 40, 0.6), ("SP_U", 33, 40, 0.6)):
        heat = b.c("." + n + "_SN") * 1.05 * volt ** 2 * khz * 1e3
        test("%s: heat of the damping resistor at %d V" % (n, volt), heat, heat, 0.05, most, "W", "3 W part" if most == 2 else "1 W part")

    # Voltages
    def ratio(topnet, out, mid=None):
        a = b.r(topnet, "." + out + "_M") + b.r("." + out + "_M", out) if mid else b.r(topnet, out)
        return corners(lambda a, c: c / (a + c), pm(a), pm(b.r(out, "GND")))

    k28, kbus, k12 = ratio("V28", "V_28"), ratio("VBUS", "V_BUS", True), ratio("+12V", "V_12_LIM")
    ov28 = corners(lambda f, v, k, o: (f * v + o) / k, lim["LIM_V"], v33, k28, (-OFF, OFF))
    ovbus = corners(lambda f, v, k, o: (f * v + o) / k, lim["LIM_V"], v33, kbus, (-OFF, OFF))
    test("28 V bus: converter off above", *ov28, 30, 36, why="charging up to 29.4 V, modules 36 V")
    test("100 V bus: converter off above", *ovbus, 100, 120, why="100 V required, TVS stands off 120 V")
    test("Gate supply: bridges off below", *corners(lambda f, v, k, o: (f * v + o) / k, lim["LIM_V"], v33, k12, (-OFF, OFF)), 9.2, 11.2, why="UCC21540 needs 9.2 V")
    ovp = corners(lambda v, k: v / k, (1.88, 2.12), corners(lambda a, c: c / (a + c), pm(b.r("V28", "SW_OVP")), pm(b.r("SW_OVP", "GND"))))
    test("Main switch: opens above", *ovp, 30, 40, why="charging up to 29.4 V, module input 40 V")
    ra, rb = b.r("V28", "SW_UVLO"), b.r("SW_UVLO", "GND")
    on = corners(lambda v, i, a, c: v * (1 + a / c) + i * a, (1.45, 1.75), (3.8e-6, 7.2e-6), pm(ra), pm(rb))
    off = corners(lambda v, h, i, a, c: (v - h) * (1 + a / c) + i * a, (1.45, 1.75), (0.12, 0.23), (3.8e-6, 7.2e-6), pm(ra), pm(rb))
    test("Main switch: closes when the bus is above", *on, 11, 17, why="lead acid battery at rest 24 V")
    test("Main switch: opens when the bus falls below", *off, 9, 16, why="battery during a start, 18 V assumed")
    test("Main switch: short circuit threshold", *corners(lambda i, r: i * r, (14e-6, 18e-6), pm(b.r("VBAT_SW", "SW_SENSE"))), 0.08, 0.14)
    en = corners(lambda v, a, c: v * (1 + a / c), (1.161, 1.365), pm(b.r("VAUX", "B5_EN")), pm(b.r("B5_EN", "GND")))
    test("5 V: starts above", *en, 9, 13)

    # Fault voltages at gates and inputs. 47 V: converter MOSFET shorted at 109 V without a battery.
    for name, src, g, c in (("Fuel valve", "F_OUT_VALVE", "OUT_VALVE_G", ".OUT_VALVE_C"), ("Igniter", "F_OUT_IGN", "OUT_IGN_G", ".OUT_IGN_C"), ("Precharge", "PRE_S", "PRE_G", ".PRE_C")):
        k = corners(lambda a, d: a / (a + d), pm(b.r(src, g)), pm(b.r(g, c)))
        test(name + ": gate voltage, 16 V to 47 V", 16 * k[0] - 0.1, 47 * k[1], 4.5, 18, why="4.5 V needed, 20 V allowed")
    for f, top_ in (("FUSE_FP", "FP_VM"), ("FUSE_SP", "SP_VM"), ("FUSE_VALVE", "F_OUT_VALVE"), ("FUSE_IGN", "F_OUT_IGN")):
        k = ratio(top_, f)
        test(f + ": reads high above", 0.7 * v33[0] / k[1], 0.7 * v33[1] / k[0], 0, 18.5, why="battery during a start")
        test(f + ": clamp current at 47 V", 0, (47 - 3.6) / b.r(top_, f) * 1e3, 0, 5, "mA")
    k = b.r("X_SW", "SW_IN"), b.r("+3V3", "SW_IN")
    test("Switch input: low level", 0, v33[1] * k[0] / sum(k), 0, 0.3 * v33[0])
    for n, out in (("X_SW", "SW_IN"), ("X_RPM", "RPM_OUT"), ("X_THR", "THROTTLE_S"), ("FUEL_P", "FUEL_P_S"), ("P5V_SENS", "MON_5V")):
        r = b.r(n, out)
        test("%s shorted to 33 V: current" % n, 0, 33 / r * 1e3, 0, 10, "mA")
        test("%s shorted to 33 V: heat in the resistor" % n, 0, 33 ** 2 / r, 0, 0.25 if n in ("X_SW", "X_RPM") else 0.125, "W")
    # Inlet sensor at the MAX31865: 2.06 V bias at the most, sensors of 50 to 200 ohm, -60 to 100 C
    rref = b.r("RTD_BIAS", "RTD_REF")
    for r0 in (50, 100, 200):
        lo, hi = r0 * 0.76, r0 * 1.39
        i = 2.06 / (rref * 0.999 + lo)
        test("Inlet sensor %d ohm: current" % r0, 0, i * 1e3, 0, 2.1, "mA")
        test("Inlet sensor %d ohm: heat, average" % r0, 0, max(i * i * lo, (2.06 / (rref + hi)) ** 2 * hi) * 0.08 * 1e3, 0, 0.1, "mW", "current during 8 % of the time")
        test("Inlet sensor %d ohm: one step" % r0, 0, rref / 32768 / (r0 * 0.00385), 0, 0.25, "C")
        test("Inlet sensor %d ohm: range" % r0, lo / rref * 100, hi / rref * 100, 1, 95, "%")
    # 10 k across the two wires at the same end: hardly any error, and a broken RTD_P wire still gives a right value
    r = b.r("RTD_F", "RTD_P")
    test("Inlet sensor: error by the resistor across the wires", 0, 10 * 10 / r / 0.385, 0, 0.1, "C", "10 ohm per wire")
    test("Inlet sensor: error with a broken wire", 0, 2 * 14e-9 * r / (1.95 / (rref + 139)) / 0.385, 0, 1, "C", "14 nA input current at 100 C, cable not counted")
    test("Inlet sensor: reference", rref, rref, 350, 10e3, "ohm", "datasheet")
    r = b.r(".X12_D", "X_12V")
    test("X_12V shorted to ground: heat in the resistor", 0, rail["+12V"][1] ** 2 / r, 0, 0.5, "W", "1 W part")

    # ESP32 current limit, datasheet of the TPS2553
    r = b.r("ESP_ILIM", "GND") / 1e3
    test("ESP32: current limit", 25230 / (r * 1.016) ** 1.016, 22980 / (r * 0.984) ** 0.94, 600, 1100, "mA", "module up to 0.5 A")

    # Gate supply while a high side stays on during the start: 2.5 mA driver current, 91 nC, half the capacitance lost
    c = b.c("BK1_VB", "BK1_SW") * 0.5
    test("Converter: bootstrap after 1 ms without a pulse", rail["+12V"][0] - 1.0 - (2.5e-3 * 1e-3 + 107e-9) / c, rail["+12V"][1], 9.2, 20)
    test("Precharge: time constant times five", 0, 5 * 4e-3 * 94, 0, 3, "s")
    return bad


def main():
    bad = check(Board())
    print("%d problems" % len(bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
