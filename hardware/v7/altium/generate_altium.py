#!/usr/bin/env python3
"""Writes the schematic of board V7 as an Altium project, module by module like V6.1.

    python3 generate_altium.py            writes the .SchDoc files and the .PrjPcb next to this script (and the KiCad files again)

Nothing is drawn twice: every module is a piece cut out of the checked KiCad drawing (../kicad/generate.py) and moved to a sheet of its own.
A module that is used several times is cut out once, its nets get neutral names. tests/check_altium.py reads the written files back and compares them.
"""
import csv
import math
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "..", "kicad")]
import generate as g                                        # noqa: E402
from sch import POWER, U, prop                              # noqa: E402
from schdoc import Doc, unique                              # noqa: E402

FLAT = {s.name: s for s in g.P.sheets}
K = 10                                                      # Altium units per step of the KiCad drawing
CHAR = 0.62                                                 # width of a letter in steps
INF = 1e9

# Footprints of the owner's library (as on V6.1). Others keep the KiCad name and have to be drawn or chosen.
OWN = {"R_0805_2012Metric": "RESC-805", "C_0805_2012Metric": "CAPC-805", "C_1210_3225Metric": "CAPC-1210", "C_1206_3216Metric": "CAPC-1206", "R_1206_3216Metric": "RESC-1206",
       "R_2512_6332Metric": "RESC6332X06N", "Fuse_1206_3216Metric": "FUSC6125X279N", "TO-263-7_TabPin4": "D\xb2-PAK 7pin", "QFN-24-1EP_4x4mm_P0.5mm_EP2.6x2.6mm": "QFN50P400X400X90-25N-D",
       "SOIC-16W_7.5x10.3mm_P1.27mm": "SOICW 16-Pin ,Package MA", "LGA-14_3x2.5mm_P0.5mm_LayoutBorder3x4y": "ICM-42688-P -n", "Crystal_SMD_3225-4Pin_3.2x2.5mm": "CX3225CA24000D0HSSCC",
       "Crystal_SMD_3215-2Pin_3.2x1.5mm": "CC7VT1A", "LED_1206_3216Metric": "LED 1206 Blue", "MountingHole_3.2mm_M3_Pad_Via": "FASTENERS M3*0.5"}
OWN_PART = {"TPH1R306PL": "SOP Advance 9", "SI7469DP": "LFPAK56E PowerPack_So-8", "TPSM63603": "B0QFN 38Pin 1.9mm", "MIMXRT1064CVJ5B": "BGA196C80P14X14_1200X1200X152", "BMP390L": "BMP390L",
            "US1D": "SMA_DO214AC DIODE", "SS110": "SMA_DO214AC DIODE", "MBR0540": "SOD2513X120N", "BC846": "SOT23-3", "ESD2CAN36DBZRQ1": "SOT23-3", "2N7002": "SOT95P230X110-3N",
            "TCAN1462V": "SOIC8-SO8", "CAT24C256": "At24c**", "ACT45B-510-2P": "ACT45B1012PTL003", "TMCS1123": "SOIC-10 DVG0010A"}
OWN_VALUE = {"4.7u VLCF5028T-4R7N1R5-2": "VLCF5028", "Programming, pins as on V6.1": "PRG", "22u AGP4233-223ME": "AGP4233"}
# One pin of the symbol on several pads of the footprint, as in the symbols of V6.1
PADS = {"SOP Advance 9": {"5": ["5", "6", "7", "8", "9"]}, "LFPAK56E PowerPack_So-8": {"5": ["5", "6"]}}


# Modules ----------------------------------------------------------------------------------------------------------
class Module:
    def __init__(self, name, title, pieces, children=(), names=None, notes=(), color=11599871):
        """pieces: (sheet, x0, y0, x1, y1). children: (module, sheet symbol name, index of its nets).
        names: for each use of the module {net of the board: net in the module}. None: used once, same names."""
        self.name, self.title, self.pieces, self.children, self.names, self.notes, self.color = name, title, pieces, children, names or [{}], notes, color
        self.cut = [piece(*p) for p in pieces]

    def parts(self):
        out = {(p.ref, p.unit) for c in self.cut for p in c["parts"]}
        for m, _, i in self.children:
            assert i or not out & m.parts(), (self.name, m.name)
            out |= m.parts() if i == 0 else set()
        return out


taken = {}


def piece(sheet, x0, y0, x1, y1, terminals=False):
    s = FLAT[sheet]
    within = lambda x, y: x0 <= x <= x1 and y0 <= y <= y1
    stud = lambda p: p.sym == "Conn_01x01"
    parts = [p for p in s.parts if p.ref[0] != "#" and within(p.x, p.y) and stud(p) == terminals]
    wires, labels = [w for w in s.wires if within(*w[0])], [l for l in s.labels if within(l[1], l[2])]
    # The short wire and the label of a terminal go with the terminal
    ends = {p.pin("1")[:2] for p in s.parts if stud(p) or p.ref[0] == "#"}
    mine = [w for w in wires if bool(set(w) & ends) == terminals]
    if terminals:
        ends &= {p.pin("1")[:2] for p in parts}
        mine = [w for w in mine if set(w) & ends]
    gone = {q for w in wires if w not in mine for q in w}
    here = {q for w in mine for q in w}
    labels = [l for l in labels if (l[1], l[2]) in here or not terminals and (l[1], l[2]) not in gone]
    for p in parts:
        assert (p.ref, p.unit) not in taken, (p.ref, "cut twice")
        taken[p.ref, p.unit] = p
        s_pins = [p.pin(n)[:2] for un, n, *_ in g.P.pins[p.sym] if un in (0, p.unit)]
        assert all(within(*q) for q in s_pins), ("pin outside of the piece", sheet, p.ref)
    for a, b in mine:
        assert within(*a) and within(*b), ("wire cut", sheet, a, b)
    return {"sheet": s, "parts": parts, "wires": mine, "labels": labels, "nc": [n for n in s.nc if within(*n)], "texts": [] if terminals else [t for t in s.texts if within(t[1], t[2]) and not re.match(r"Phase [UVW12]|Fuel valve$", t[0])]}


def bridge_names(m, p):
    x = "%s%s_" % (m, p)
    return {m + "_VP": "VP", "%s_%s" % (m, p): "OUT", x + "HO": "HO", x + "LO": "LO", x + "VB": "VB", "%s_I%s" % (m, p): "I", "%s_I%s_A" % (m, p): "I_A", "%s_V%s" % (m, p): "V",
            x + "HG": "HG", x + "LG": "LG", x + "SRC": "SRC"}


def driver_names(m):
    d = {}
    for p in "UVW":
        x = "%s%s_" % (m, p)
        d.update({"%s_H%s" % (m, p): "H" + p, "%s_L%s" % (m, p): "L" + p, "%s_H%s_R" % (m, p): "HIN_" + p, "%s_L%s_R" % (m, p): "LIN_" + p, x + "VB": "VB_" + p, x + "HO": "HO_" + p, "%s_%s" % (m, p): "VS_" + p, x + "LO": "LO_" + p})
    return d


def esc_names(m):
    d = {"TRIP_" + m: "TRIP", "FUSE_" + m: "FUSE", m + "_VM": "VM", m + "_VP": "VP", m + "_GLIM": "GLIM", m + "_ISUM": "ISUM"}
    for p in "UVW":
        x = "%s%s_" % (m, p)
        d.update({"%s_H%s" % (m, p): "H" + p, "%s_L%s" % (m, p): "L" + p, "%s_%s" % (m, p): "OUT_" + p, "%s_I%s" % (m, p): "I" + p, "%s_I%s_A" % (m, p): "I%s_A" % p, "%s_V%s" % (m, p): "V" + p,
                  "%s_ADC_%s" % (m, p): "ADC_" + p, x + "VB": "VB_" + p, x + "HO": "HO_" + p, x + "LO": "LO_" + p})
    return d


def phase_names(i):
    p = "BK%d_" % i
    return dict([("BK_H%d" % i, "PWM_H"), ("BK_L%d" % i, "PWM_L"), ("BK_I%d" % i, "I")] + [(p + n, n) for n in ("INA", "INB", "DT", "VB", "HO", "SW", "LO", "HG", "LG", "L")])


GREEN, BLUE_, ORANGE, GREY = 8454016, 16764057, 10079487, 14461039
M = Module
SENSE = M("ACS37800_CURRENT_SENS", "Power monitor in the battery line", [("battery", 37, 15, 182, 50)], color=GREEN)
SWITCH_ = M("MAIN_SWITCH", "Main switch: battery to the 28 V bus", [("battery", 10, 58, 252, 148)], color=GREEN)
PRE = M("PRECHARGE", "Precharge of the 28 V bus", [("battery", 254, 50, 330, 148)], color=GREEN)
AUX = M("VAUX", "Feed of the auxiliary supplies", [("battery", 10, 150, 146, 194)], color=GREEN)
PMU = M("PMU", "28 V side: monitor, main switch, precharge, bulk capacitors", [("battery", 184, 15, 240, 50), ("battery", 148, 150, 300, 194)],
        [(SENSE, "U_ACS37800", 0), (SWITCH_, "U_MAIN_SWITCH", 0), (PRE, "U_PRECHARGE", 0), (AUX, "U_VAUX", 0)], color=ORANGE)

PHASE = M("BUCK28_PHASE", "One phase of the converter, 80 kHz", [("converter", 12, 10, 170, 112)], names=[phase_names(1), phase_names(2)], color=GREEN)
BUCK = M("BUCK28", "Two-phase converter, 100 V to 28 V", [("converter", 12, 113, 330, 186), ("converter", 12, 187, 330, 200)], [(PHASE, "U_PHASE_1", 0), (PHASE, "U_PHASE_2", 1)], color=ORANGE)

DRIVER = M("FD6288Q", "Three phase gate driver", [("starter", 10, 10, 212, 62.5), ("starter", 270, 10, 320, 35)], names=[driver_names(m) for m in ("ST", "FP", "SP")], color=BLUE_)
HB100 = M("Half-Bridge IPF067N20NM6", "Half bridge for the 100 V bus", [("starter", 12, 63, 114, 128), ("starter", 216, 14, 270, 30), ("starter", 170, 134, 204, 170)],
          names=[bridge_names("ST", p) for p in "UVW"], color=GREEN)
HB28 = M("Half-Bridge TPH1R306PL", "Half bridge for the 28 V bus", [("pump", 12, 63, 114, 128), ("pump", 216, 14, 270, 30), ("pump", 90, 160, 124, 192)],
         names=[bridge_names(m, p) for m in ("FP", "SP") for p in "UVW"], color=GREEN)
# The other uses of these modules are not cut, only counted
ESC_P = M("ESC_POWER", "Starter and generator bridge, 100 V bus", [("starter", 12, 132, 84, 188), ("starter", 86, 132, 169, 157), ("starter", 270, 36, 320, 56), ("starter", 10, 190, 150, 215)],
          [(DRIVER, "U_FD6288Q", 0)] + [(HB100, "U_HB_" + p, i) for i, p in enumerate("UVW")], names=[esc_names("ST")], color=ORANGE)
ESC_N = M("ESC_NORMAL", "Pump and separator bridge, 28 V bus", [("pump", 12, 132, 84, 188), ("pump", 85, 132, 128, 157), ("pump", 129, 132, 228, 157), ("pump", 229, 130, 270, 157), ("pump", 192, 159, 330, 197), ("pump", 270, 36, 320, 56), ("pump", 10, 190, 150, 215)],
          [(DRIVER, "U_FD6288Q", 1)] + [(HB28, "U_HB_" + p, i) for i, p in enumerate("UVW")], names=[esc_names("FP"), esc_names("SP")], color=ORANGE)

TRIP = M("TRIP", "Hardware trip, works without any code", [("trip", 0, 0, 330, 220)], color=ORANGE)

B12 = M("TPSM63603_12V", "12 V for the gate drivers", [("supply", 10, 14, 168, 82), ("supply", 206, 92, 237, 120)], color=GREEN)
B5 = M("TPSM63603_5V", "5 V", [("supply", 169, 14, 330, 82), ("supply", 170, 90, 205, 120)], color=GREEN)
B3 = M("TPSM63603_3V3", "3.3 V for the processor", [("supply", 10, 84, 168, 155), ("supply", 238, 92, 330, 120)], color=GREEN)
SNVS = M("LDO_SNVS", "Always-on 3.3 V for the clock domain", [("supply", 172, 126, 330, 160)], color=GREEN)
SUPPLY = M("SUPPLY", "Auxiliary supplies from VAUX", [("supply", 10, 164, 91, 194), ("supply", 91.5, 164, 330, 194)],
           [(B12, "U_12V", 0), (B5, "U_5V", 0), (B3, "U_3V3", 0), (SNVS, "U_SNVS", 0)], color=ORANGE)

MCU = M("Mcu", "Processor: signals", [("mcu_io", 0, 0, 330, 220)], color=3326705)
MCU_P = M("Mcu_Power", "Processor: supply, clocks, reset, boot", [("mcu_power", 0, 0, 330, 220)], color=3326705)

ADC = M("ADC_SLOW", "Slow signals: ADC with SPI, temperatures", [("analog", 10, 10, 77, 76), ("analog", 78, 14, 330, 46.5)], color=GREEN)
CIT = M("CIT_RTD", "Inlet air temperature", [("analog", 112, 47, 189, 116)], color=GREEN)
EGT = M("EGT_THERMOCOUPLE", "Exhaust gas temperature", [("analog", 189.5, 49, 330, 116)], color=GREEN)
IMU = M("ICM-42688-P_IMU", "Motion sensor", [("analog", 10, 116.5, 130, 156)], color=GREEN)
BMP = M("BMP390L", "Air pressure", [("analog", 130.5, 116.5, 220, 156)], color=GREEN)
EEP = M("EEprom", "Memory for settings and running hours", [("analog", 220.5, 116.5, 330, 156)], color=GREEN)
ANALOG = M("ANALOG", "Sensors and memory", [("analog", 10, 76.5, 111.5, 115), ("analog", 10, 157, 70, 195), ("analog", 70.5, 157, 330, 195)],
           [(ADC, "U_ADC_SLOW", 0), (CIT, "U_CIT_RTD", 0), (EGT, "U_EGT", 0), (IMU, "U_IMU", 0), (BMP, "U_BMP390L", 0), (EEP, "U_EEprom", 0)], color=ORANGE)

PCH = M("MOSFET_PCH_SWITCH", "Switched 28 V output with fuse", [("io", 11, 13, 131, 71)],
        names=[{a: "IN", "OUT_" + b: "OUT", "F_OUT_" + b: "VF", "FUSE_" + b: "FUSE", "OUT_%s_G" % b: "G", "OUT_%s_B" % b: "B"} for a, b in (("FUEL_VALVE", "VALVE"), ("IGNITION", "IGN"))], color=GREEN)
CAN = M("CAN Driver", "CAN transceiver", [("io", 12, 85, 116, 112)], names=[{t: "TX", r: "RX", b: "STB"} for t, r, b in (("CAN_TX", "CAN_RX", "CAN_STB"), ("ESP_CTX", "ESP_CRX", "ESP_STB"))], color=GREEN)
IO = M("IO", "Fuel valve, igniter, CAN, connector to the aircraft", [("io", 116.5, 85, 330, 122), ("io", 10, 124, 168, 195), ("io", 168.5, 124, 330, 195), ("io", 10, 71.5, 300, 75)],
       [(PCH, "U_FUEL_VALVE", 0), (PCH, "U_IGNITER", 1), (CAN, "U_CAN", 0)], color=ORANGE)

ESPS = M("ESP32_SUPPLY", "Supply of the ESP32 with current limit", [("esp32", 128, 10, 330, 46)], color=GREEN)
USB = M("ESP32_USB", "USB for flashing and debugging", [("esp32", 128, 118, 330, 200)], color=GREEN)
ESP = M("ESP32", "ESP32-S3: web station", [("esp32", 0, 10, 126, 110), ("esp32", 128, 47, 330, 86)], [(ESPS, "U_ESP32_SUPPLY", 0), (USB, "U_USB", 0), (CAN, "U_CAN", 1)], color=ORANGE)

MAIN = M("Main", "Jetcu ECU, board V7", [("battery", 8, 18, 36, 27, True), ("battery", 8, 28, 36, 34, True)] + [(b, 62 + 100 * k, 94, 90 + 100 * k, 98, True) for b in ("starter", "pump", "separator") for k in range(3)]
         + [("io", 20, 28, 40, 32, True), ("io", 140, 28, 160, 32, True), ("supply", 10, 195.5, 230, 215)],
         [(PMU, "U_PMU", 0), (BUCK, "U_BUCK28", 0), (ESC_P, "U_STARTER", 0), (ESC_N, "U_PUMP", 0), (ESC_N, "U_SEPARATOR", 1), (TRIP, "U_TRIP", 0), (SUPPLY, "U_SUPPLY", 0), (MCU, "U_Mcu", 0),
          (MCU_P, "U_Mcu_Power", 0), (ANALOG, "U_ANALOG", 0), (IO, "U_IO", 0), (ESP, "U_ESP32", 0)])
MODULES = [MAIN, PMU, SENSE, SWITCH_, PRE, AUX, BUCK, PHASE, ESC_P, ESC_N, DRIVER, HB100, HB28, TRIP, SUPPLY, B12, B5, B3, SNVS, MCU, MCU_P, ANALOG, ADC, CIT, EGT, IMU, BMP, EEP, IO, PCH, CAN, ESP, ESPS, USB]

# Nets and ports ---------------------------------------------------------------------------------------------------
ON = {}                                                     # net: {(part, unit)}
KIND = {}                                                   # (part, unit), net: types of the pins
for s_ in g.P.sheets:
    for p_ in s_.parts:
        for un_, n_, _, _, _, _, t_, _ in g.P.pins[p_.sym]:
            net_ = g.P.intent.get((p_.ref, n_))
            if p_.ref[0] != "#" and net_ and un_ in (0, p_.unit):
                ON.setdefault(net_, set()).add((p_.ref, p_.unit))
                KIND.setdefault(((p_.ref, p_.unit), net_), set()).add(t_)


def shared(net):
    return net in POWER


def first_parts(m, index=0):
    """Parts of one use of the module on the board, found by the first use."""
    out = {(p.ref, p.unit) for c in m.cut for p in c["parts"]}
    for c, _, i in m.children:
        out |= first_parts(c) if i == 0 else other_parts(c, i)
    return out


def other_parts(m, i):
    """Parts of a further use: everything on the nets of that use that has no other home. Only the nets matter here."""
    return {("use %d of %s" % (i, m.name), 0)}


def ports(m):
    """[(net in the module, net of the board at the first use, io)]. Leaves the module at the first use."""
    if hasattr(m, "_ports"):
        return m._ports
    inside, nets, io = first_parts(m), {}, {}
    for c in m.cut:
        for p in c["parts"]:
            for un, n, *_ in g.P.pins[p.sym]:
                net = g.P.intent.get((p.ref, n))
                if net and un in (0, p.unit):
                    nets.setdefault(net, set()).update(KIND[(p.ref, p.unit), net])
    covered = {}
    for c, _, i in m.children:
        for local, net, kind in ports(c):
            f = use(c, i, local, net)
            nets.setdefault(f, set()).add(("input", "output", "passive")[{2: 0, 1: 1, 0: 2}[kind]])
            if i:
                covered[f] = covered.get(f, 0) + 1
    out = []
    for net, kinds in nets.items():
        if shared(net) or net[0] == ".":
            continue
        outside = ON[net] - inside
        if outside and net in covered:
            # Parts of a further use of a child are not "outside". They are the ones that have no home at all
            outside = {q for q in outside if q in taken}
        if outside:
            k = 1 if kinds & {"output", "power_out", "open_collector", "tri_state"} else 2 if kinds & {"input"} else 0
            out.append((m.names[0].get(net, net), net, k))
    m._ports = sorted(out)
    return m._ports


def use(m, i, local, net):
    """Net of the board that a port has at use i."""
    if i == 0 or m.names == [{}]:
        return net
    back = {v: k for k, v in m.names[i].items()}
    return back.get(local, net)


def sides(lst):
    """Inputs and supplies to the left, outputs and measured values to the right. lst: [(name, io)]"""
    order = lambda n: [int(x) if x.isdigit() else x for x in re.split(r"(\d+)", n)]
    lst = sorted(lst, key=lambda q: order(q[0]))
    if len(lst) > 50:                                       # processor: every pin works in both directions, so just two halves
        k = (len(lst) + 1) // 2
        return [n for n, _ in lst[:k]], [n for n, _ in lst[k:]]
    into = r"V28|VBUS|VAUX|VBAT|VP|VB|[HL]O|(\w+_)?[HL][UVW]|IN|PWM_\w|BK_[HL]\d|CFG\d+|I2C2_\w+|EE_\w+|\w+_EN|PRECHARGE|BOOT\d|SWD\w+|ESP_BOOT|\w+_CS|SW_GATE"
    out = r"OUT.*|I[UVW]?(_A)?|V[UVW]?|ADC_\w|FUSE.*|ISUM|TRIP|BK_I\d|V_28|V_BUS|CAN_[HL]|RPM_OUT|SW_IN|THROTTLE_S|FUEL_P_S"
    left = [n for n, io in lst if re.fullmatch(into, n) or io != 1 and not re.fullmatch(out, n)]
    return left, [n for n, _ in lst if n not in left]


# Drawing ----------------------------------------------------------------------------------------------------------
def symbol_shapes(sym, unit):
    out = []
    num = lambda a: (float(a[1]) / U, float(a[2]) / U)
    for u in g.P.sym[sym]:
        if not (isinstance(u, list) and u[0] == "symbol"):
            continue
        un, st = (int(v) for v in u[1].split("_")[-2:])
        if st > 1 or un not in (0, unit):
            continue
        for e in u:
            if not isinstance(e, list) or e[0] == "pin":
                continue
            d = {a[0]: a for a in e if isinstance(a, list)}
            fill = d["fill"][1][1] if "fill" in d else "none"
            fill = None if fill == "none" else fill
            w = 2 if "stroke" in d and float(d["stroke"][1][1]) >= 0.4 else 1
            if e[0] == "polyline":
                pts = [num(a) for a in d["pts"][1:]]
                out.append(("poly", pts, fill if len(pts) > 2 else None, w))
            elif e[0] == "rectangle":
                a, b = num(d["start"]), num(d["end"])
                out.append(("poly", [a, (b[0], a[1]), b, (a[0], b[1])] + ([] if fill else [a]), fill, w))
            elif e[0] == "circle":
                out.append(("arc", num(d["center"]), float(d["radius"][1]) / U, 0, 360, w))
            elif e[0] == "arc":
                (x1, y1), (x2, y2), (x3, y3) = num(d["start"]), num(d["mid"]), num(d["end"])
                q = 2 * (x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2))
                a, b, c = x1 * x1 + y1 * y1, x2 * x2 + y2 * y2, x3 * x3 + y3 * y3
                cx, cy = (a * (y2 - y3) + b * (y3 - y1) + c * (y1 - y2)) / q, (a * (x3 - x2) + b * (x1 - x3) + c * (x2 - x1)) / q
                ang = [math.degrees(math.atan2(y - cy, x - cx)) % 360 for x, y in ((x1, y1), (x2, y2), (x3, y3))]
                ccw = (ang[1] - ang[0]) % 360 < (ang[2] - ang[0]) % 360
                out.append(("arc", (cx, cy), math.hypot(x1 - cx, y1 - cy), ang[0] if ccw else ang[2], ang[2] if ccw else ang[0], w))
            elif e[0] == "text":
                out.append(("text", num(d["at"]), str(e[1])))
    return sorted(out, key=lambda e: not (e[0] == "poly" and e[2] == "background"))   # what is drawn later covers what is under it


def pin_details(sym):
    """{(unit, number): (length in steps, name shown, number shown)}"""
    out, s = {}, g.P.sym[sym]
    top = {a[0]: a for a in s if isinstance(a, list)}
    for u in s:
        if isinstance(u, list) and u[0] == "symbol":
            un = int(u[1].split("_")[-2])
            for p in u:
                if isinstance(p, list) and p[0] == "pin":
                    d = {a[0]: a for a in p if isinstance(a, list)}
                    out[un, str(d["number"][1])] = (float(d["length"][1]) / U, "hide" not in top.get("pin_names", []), "hide" not in top.get("pin_numbers", []))
    return out


def place(doc, p, put, module):
    """put: position on the KiCad drawing in steps to Altium units"""
    sym, unit = p.sym, p.unit
    at = lambda q: put(*p.pos(*q))
    turn = lambda a: (180 - a if p.mirror else a) + p.rot
    units = sorted({q[0] for q in g.P.pins[sym]} - {0}) or [1]
    detail = pin_details(sym)
    prims, pins = {}, {}
    for u in units:
        l = prims.setdefault(u, [])
        for e in symbol_shapes(sym, u):
            if e[0] == "poly":
                l.append(("poly", [at(q) for q in e[1]], e[2], e[3]))
            elif e[0] == "arc":
                a0, a1 = turn(e[3]) % 360, turn(e[4]) % 360
                if p.mirror:
                    a0, a1 = a1, a0
                if e[4] - e[3] == 360:
                    a0, a1 = 0, 360
                l.append(("arc", at(e[1]), e[2] * K, a0, a1 or 360, e[5]))
            else:
                l.append(("text", at(e[1]), e[2]))
        l, count = pins.setdefault(u, []), {}
        mine = [q for q in g.P.pins[sym] if q[0] in (0, u)]
        for _, num, _, x, y, *_ in mine:
            count.setdefault((x, y), []).append(num)
        seen = set()
        for un, num, name, x, y, ang, kind, hidden in mine:
            length, sn, sd = detail[un, num]
            first = (x, y) not in seen
            seen.add((x, y))
            stack = count[x, y]
            direction = ((ang + 180) % 360 // 90 + p.rot // 90) % 4
            if p.mirror and direction % 2 == 0:
                direction = 2 - direction
            tip = at((x, y))
            l.append((num, name, kind if kind != "free" else "passive", *tip, direction, length * K, first and sn and name != "~", first and sd and len(stack) == 1))
            if first and sd and len(stack) > 1:
                # Several pads at one place: their numbers as a text over the pin
                short = ",".join(stack) if len(stack) <= 6 else "%s +%d" % (stack[0], len(stack) - 1)
                dx, dy = ((1, 0), (0, 1), (-1, 0), (0, -1))[direction]
                prims[u].append(("text", (tip[0] - dx * length * K / 2 + (0 if dx else 7 + 2 * len(short)), tip[1] - dy * length * K / 2 + (5 if dx else 0)), short))
    # Where the designator and the value stand, as in sch.py
    shown = g.P.pins[sym]
    two = len({q[1] for q in shown}) == 2
    horizontal = two and p.pin(shown[0][1])[1] == p.pin(shown[1][1])[1]
    if p.text:
        (rx, ry, rj), (vx, vy, vj) = p.text
    elif horizontal:
        d = 3.0 if sym == "FerriteBead" else 1.9
        (rx, ry, rj), (vx, vy, vj) = (0, -d, None), (0, d, None)
    elif two:
        (rx, ry, rj), (vx, vy, vj) = (1.9, -0.7, "left"), (1.9, 0.7, "left")
    elif sym.startswith("Q_") or len({q[1] for q in shown}) == 3 or sym in ("TPH1R306PL", "IPF067N20NM6", "SI7469DP"):
        (rx, ry, rj), (vx, vy, vj) = (4, -1, "left"), (4, 0.6, "left")
    else:
        f = lambda q: (float(q[1]) / U * (-1 if p.mirror else 1), -float(q[2]) / U, "left")
        (rx, ry, rj), (vx, vy, vj) = f(prop(g.P.sym[sym], "Reference")[3]), f(prop(g.P.sym[sym], "Value")[3])
    just = {"left": 3, None: 4, "right": 5}
    # Texts of parts next to a wire on the right: the pull-down of a gate
    ref, value = (p.ref, *put(p.x + rx, p.y + ry), just[rj]), (p.value, *put(p.x + vx, p.y + vy), just[vj])
    fp = p.fp.split(":")[-1]
    fp = OWN_VALUE.get(p.value) or OWN_PART.get(sym) or OWN.get(fp) or fp
    params = {"Value": p.value, "Footprint in KiCad": p.fp.split(":")[-1]}
    if p.fields.get("dnp"):
        params["Fitted"] = "No"
        value = (value[0] + "  NOT FITTED",) + value[1:]
    order = g.ORDER.get(p.value) or g.GENERIC.get(p.fp.split(":")[-1][:2], "")
    if order:
        params["Order"] = order
    clean = lambda t: t.replace("|", "/").encode("ascii", "replace").decode() if "\xb2" not in t else t
    x, y = put(p.x, p.y)
    doc.component(sym, clean(str((prop(g.P.sym[sym], "ki_description") or ["", "", sym])[2])), x, y, p.rot, unit, len(units), prims, pins, ref, value,
                  {k: clean(v) for k, v in params.items()}, fp, PADS.get(fp, {}), "%s/%s/%d" % (module, p.ref, unit))


def extent(c, name):
    xs, ys = [], []
    for p in c["parts"]:
        for un, n, _, px, py, *_ in g.P.pins[p.sym]:
            if un in (0, p.unit):
                x, y = p.pos(px, py)
                xs.append(x), ys.append(y)
        for e in symbol_shapes(p.sym, p.unit):
            for q in e[1] if e[0] == "poly" else [e[1]]:
                x, y = p.pos(*q)
                xs.append(x), ys.append(y)
        if len(g.P.pins[p.sym]) <= 9:
            xs.append(p.x + 4 + CHAR * len(p.value))
    for a, b in c["wires"]:
        xs += [a[0], b[0]]
        ys += [a[1], b[1]]
    for net, x, y, dx, dy in c["labels"]:
        w = CHAR * len(name(net)) + 1 + (2 if net in POWER else 0)
        xs += [x, x + dx * w]
        ys += [y - 1, y + dy * w]
    for t, x, y, size in c["texts"]:
        lines = t.split("\n")
        xs += [x, x + max(map(len, lines)) * (0.95 if size > 2.2 else CHAR * 0.9)]
        ys += [y - 1.6, y + 1.3 * (len(lines) - 1)]
    return math.floor(min(xs)), math.floor(min(ys)), math.ceil(max(xs)), math.ceil(max(ys))


def cuts(c):
    """Wires cut where something is connected, so that every connection is at the end of a wire."""
    at = {q for w in c["wires"] for q in w}
    for p in c["parts"]:
        at |= {p.pin(n)[:2] for un, n, *_ in g.P.pins[p.sym] if un in (0, p.unit)}
    out, ends = {}, {}
    for a, b in c["wires"]:
        on = sorted(q for q in at if min(a[0], b[0]) <= q[0] <= max(a[0], b[0]) and min(a[1], b[1]) <= q[1] <= max(a[1], b[1]))
        for v in zip(on, on[1:]):
            out[v] = 1
    for v in out:
        for q in v:
            ends[q] = ends.get(q, 0) + 1
    for p in c["parts"]:
        for q in {p.pin(n)[:2] for un, n, *_ in g.P.pins[p.sym] if un in (0, p.unit)}:
            ends[q] = ends.get(q, 0) + 1
    return list(out), [q for q, n in ends.items() if n > 2]


def draw(m, number):
    rename = lambda net: m.names[0].get(net, net)
    if len(m.names) > 1 or m.names[0]:
        for c in m.cut:                                     # a net that stays in a module needs no prefix
            for net, *_ in c["labels"]:
                assert shared(net) or net[0] == "." or net in m.names[0] or ON[net] - first_parts(m) or len(m.names) == 1, (m.name, "net without a neutral name", net)
    items = []                                              # (width, height, draw function)
    symbols = []
    for c, label, i in m.children:
        back = {}
        for local, net, io in ports(c):
            back[local] = (rename(use(c, i, local, net)), io)
        left, right = sides([(k, back[k][1]) for k in back])
        lw, rw = ([max([len(x) for x in l] or [0]) for l in (left, right)])
        la, ra = ([max([len(back[x][0]) for x in l] or [0]) for l in (left, right)])
        n = max(len(left), len(right), 2)
        w = max(math.ceil((lw + rw) * 0.75) + 6, math.ceil(max(len(label), 0) * 1.1) + 2, 14)
        pad, pad2 = math.ceil(la * CHAR * 1.05) + 3, math.ceil(ra * CHAR * 1.05) + 3
        symbols.append((pad + w + pad2, 2 * n + 7, ("sheet", c, label, left, right, back, w, 2 * n + 1, pad, pad2)))
    for c in m.cut:
        x0, y0, x1, y1 = extent(c, rename)
        items.append((x1 - x0, y1 - y0, ("piece", c, x0, y0)))
    # Rows, sheet symbols first
    room = {"Main": 230}.get(m.name, 0) or max([170] + [i[0] for i in items + symbols])
    placed, x, y, row = [], 0, 0, 0
    for group in (symbols, items):
        for w, h, d in group:
            if x and x + w > room:
                x, y, row = 0, y + row + 5, 0
            placed.append((x, y, d))
            x, row = x + w + 6, max(row, h)
        x, y, row = 0, y + (row + 6 if group else 0), 0
    width = max(px + (d[6] + d[8] + d[9] if d[0] == "sheet" else extent(d[1], rename)[2] - d[2]) for px, _, d in placed)
    mine = {q[0]: q for q in ports(m)} if m is not MAIN else {}
    left, right = ([mine[n] for n in l] for l in sides([(q[0], q[2]) for q in mine.values()]))
    longest = max([len(q[0]) for q in left + right] or [0])
    pw = math.ceil(longest * CHAR) + 3                      # port
    side = 2 * pw + 6 if longest else 0                     # port, wire with label, gap
    high = max(y, 3 * max(len(left), len(right)) + 2)
    X0, top = 4 + side, 10
    W, H = (X0 + width + (side if right else 0) + 5) * K, max((top + high + 13) * K, 400)
    W = max(W, 700)
    doc = Doc(m.name, W, H, "Jetcu V7: " + m.title, number, len(MODULES), g.REV, g.DATE)
    conv = lambda ox, oy: lambda x, y: (round((x + ox) * K, 4), round(H - (y + oy) * K, 4))
    zero = conv(0, 0)
    doc.text(m.title, *zero(4, 6), font=2)
    if m.names != [{}] and len(m.names) > 1:
        doc.text("This sheet is used %d times. Designators get a letter for each use." % len(m.names), *zero(4, 8))
    if m is MAIN:
        doc.text("Made by hardware/v7/altium/generate_altium.py. Not built, not tested. See docs/BOARD_V7_SCHEMATIC.md", *zero(4, 8))
    for lst, at_right in ((left, False), (right, True)):
        for i, (local, net, io) in enumerate(lst):
            yy = top + 2 + 3 * i
            if at_right:
                a = X0 + width + 3 + pw
                doc.port(local, *zero(a + 1, yy), pw * K, io)
                doc.wire([zero(a - pw, yy), zero(a + 1, yy)])
                doc.label(local, *zero(a - pw, yy))
            else:
                doc.port(local, *zero(4, yy), pw * K, io)
                doc.wire([zero(4 + pw, yy), zero(4 + 2 * pw + 1, yy)])
                doc.label(local, *zero(4 + pw + 1, yy))
    for px, py, d in placed:
        if d[0] == "sheet":
            _, c, label, l, r, back, w, h, pad, pad2 = d
            x, y = X0 + px + pad, top + py + 3
            doc.sheet(label, c.name, *zero(x, y), w * K, h * K, [(n, sd, (1 + 2 * i) * K, back[n][1]) for sd, lst in ((0, l), (1, r)) for i, n in enumerate(lst)], c.color)
            for lst, at_right in ((l, False), (r, True)):
                for i, n in enumerate(lst):
                    yy = y + 1 + 2 * i
                    if at_right:
                        doc.wire([zero(x + w, yy), zero(x + w + pad2 - 1, yy)])
                        doc.label(back[n][0], *zero(x + w + 1, yy))
                    else:
                        doc.wire([zero(x - pad + 1, yy), zero(x, yy)])
                        doc.label(back[n][0], *zero(x - pad + 1, yy))
            continue
        _, c, x0, y0 = d
        put = conv(X0 + px - x0, top + py - y0)
        segments, dots = cuts(c)
        for a, b in segments:
            doc.wire([put(*a), put(*b)])
        for q in dots:
            doc.junction(*put(*q))
        for q in c["nc"]:
            doc.noerc(*put(*q))
        for net, x, y, dx, dy in c["labels"]:
            if net in POWER:
                doc.power(net, *put(x, y), {(1, 0): 0, (0, -1): 1, (-1, 0): 2, (0, 1): 3}[dx, dy])
            else:
                w = math.ceil(CHAR * len(rename(net)))
                # The label sits on its wire; a short wire gets longer, so that the name has something to stand on
                ends = [q for v in segments for q in v]
                if ends.count((x, y)) == 1 and not any(p.pin(n)[:2] == (x, y) for p in c["parts"] for un, n, *_ in g.P.pins[p.sym] if un in (0, p.unit)):
                    free = True
                    doc.wire([put(x, y), put(x + dx * w, y + dy * w)])
                else:
                    free = False
                if dy == 0:
                    doc.label(rename(net), *put(x - w if free and dx < 0 else x, y))
                elif free:
                    doc.label(rename(net), *put(x, y + (w if dy > 0 else 0)), vertical=True)
                else:
                    doc.label(rename(net), *put(x, y))
        for t, x, y, size in c["texts"]:
            for i, line in enumerate(t.split("\n")):
                doc.text(line, *put(x, y + 1.3 * i), font=2 if size > 2.2 else 1, color=16711680)
        for p in c["parts"]:
            place(doc, p, put, m.name)
    doc.save(os.path.join(HERE, m.name + ".SchDoc"))
    return doc


def main():
    missing = {(p.ref, p.unit) for s in g.P.sheets for p in s.parts if p.ref[0] != "#"} - set(taken)
    rest = [p for s in g.P.sheets for p in s.parts if (p.ref, p.unit) in missing]
    known = ("starter", "pump", "separator", "converter", "io", "esp32")
    assert all(p.sheet.name in known for p in rest), "parts in no module: %s" % sorted((p.sheet.name, p.ref) for p in rest if p.sheet.name not in known)
    for f in os.listdir(HERE):
        if f.endswith(".SchDoc"):
            os.remove(os.path.join(HERE, f))
    docs = [draw(m, i) for i, m in enumerate(MODULES, 1)]
    with open(os.path.join(HERE, "JetcuV7.PrjPcb"), "w", newline="\r\n") as f:
        f.write(PROJECT)
        for i, d in enumerate(docs, 1):
            f.write("[Document%d]\nDocumentPath=%s.SchDoc\nAnnotationEnabled=1\nAnnotateStartValue=1\nAnnotationIndexControlEnabled=0\nAnnotateSuffix=\nAnnotateScope=All\nAnnotateOrder=%d\nDoLibraryUpdate=1\n"
                    "DoDatabaseUpdate=1\nClassGenCCAutoEnabled=1\nClassGenCCAutoRoomEnabled=0\nClassGenNCAutoScope=None\nDItemRevisionGUID=\nGenerateClassCluster=0\nDocumentUniqueId=%s\n\n" % (i, d.name, i - 1, d.uid))
        f.write(PROJECT_END)
    print("%d Altium sheets, %d parts drawn" % (len(docs), len(taken)))


PROJECT = """[Design]
Version=1.0
HierarchyMode=0
ChannelRoomNamingStyle=0
ReleasesFolder=
ChannelDesignatorFormatString=$Component$ChannelAlpha
ChannelRoomLevelSeperator=_
OpenOutputs=1
ArchiveProject=0
TimestampOutput=0
SeparateFolders=0
TemplateLocationPath=
PinSwapBy_Netlabel=1
PinSwapBy_Pin=1
AllowPortNetNames=0
AllowSheetEntryNetNames=1
AppendSheetNumberToLocalNets=0
NetlistSinglePinNets=0
DefaultConfiguration=
UserID=0xFFFFFFFF
DefaultPcbProtel=1
DefaultPcbPcad=0
ReorderDocumentsOnCompile=1
NameNetsHierarchically=0
PowerPortNamesTakePriority=1
PushECOToAnnotationFile=1

[Preferences]
PrefsVaultGUID=
PrefsRevisionGUID=

"""
PROJECT_END = """[Annotate]
SortOrder=3
SortLocation=0
ReplaceSubparts=0
MatchParameter1=Comment
MatchStrictly1=1
MatchParameter2=Library Reference
MatchStrictly2=1
PhysicalNamingFormat=$Component_$RoomName
GlobalIndexSortOrder=3
GlobalIndexSortLocation=0
"""

if __name__ == "__main__":
    main()
