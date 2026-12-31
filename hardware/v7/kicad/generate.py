#!/usr/bin/env python3
"""Writes the schematic of board V7. Needs the KiCad 7 symbol libraries (package kicad-symbols).

    python3 generate.py            writes the .kicad_sch files next to this script
The processor pins come from ../pins.csv, so the schematic and the pin assignment cannot drift apart.
"""
import csv
import json
import os

from sch import Project, Q, box, dump, prop, renumber, symbol, uid

HERE = os.path.dirname(os.path.abspath(__file__))
REV, DATE = "V7 draft 9", "2026-12-31"

R8, C8, C6 = "Resistor_SMD:R_0805_2012Metric", "Capacitor_SMD:C_0805_2012Metric", "Capacitor_SMD:C_0603_1608Metric"
C10, C1206, C2220 = "Capacitor_SMD:C_1210_3225Metric", "Capacitor_SMD:C_1206_3216Metric", "Capacitor_SMD:C_2220_5750Metric"
R12, R25, CP = "Resistor_SMD:R_1206_3216Metric", "Resistor_SMD:R_2512_6332Metric", "Capacitor_THT:CP_Radial_D12.5mm_P5.00mm"
STUD = "MountingHole:MountingHole_3.2mm_M3_Pad_Via"

P = Project("jetcu_v7")

# Symbols ----------------------------------------------------------------------------------------------------------
for l, n in [("Device", "R"), ("Device", "C"), ("Device", "C_Polarized"), ("Device", "L"), ("Device", "LED"), ("Device", "Fuse"),
             ("Device", "D_Zener"), ("Device", "Thermistor_NTC"), ("Device", "Crystal"), ("Device", "Crystal_GND24"), ("Device", "FerriteBead"),
             ("Diode", "US1D"), ("Diode", "MBR0540"), ("Diode", "SS110"), ("Diode", "BAT54C"), ("Diode", "BAV70"), ("Device", "Polyfuse"), ("Connector", "TestPoint"), ("Transistor_BJT", "BC846"), ("Transistor_FET", "2N7002"),
             ("Amplifier_Current", "INA241A2xD"), ("Comparator", "LMV339"), ("Regulator_Linear", "AP2112K-3.3"),
             ("Power_Management", "LM5060"), ("Sensor_Temperature", "MAX31856"), ("Sensor_Temperature", "MAX31865xAP"), ("RF_Module", "ESP32-S3-WROOM-1"),
             ("Power_Protection", "USBLC6-2SC6"), ("Memory_EEPROM", "CAT24C256"),
             ("Connector", "USB_C_Receptacle_USB2.0_16P"), ("Connector_Generic", "Conn_01x01"), ("Connector_Generic", "Conn_01x02"),
             ("Connector_Generic", "Conn_01x03"), ("Connector_Generic", "Conn_01x06"), ("Connector_Generic", "Conn_01x07"), ("Connector_Generic", "Conn_01x08"), ("Jumper", "SolderJumper_2_Open"), ("Jumper", "SolderJumper_2_Bridged"),
             ("power", "GND"), ("power", "+3V3"), ("power", "+3.3VA"), ("power", "+5V"), ("power", "+12V"), ("power", "PWR_FLAG")]:
    P.use(symbol(l, n))

# The library calls SDO of the MAX31856 an output. It is off while CS is high, like the one of the MAX31865 on the same line
for unit in P.sym["MAX31856"]:
    for pin in unit if isinstance(unit, list) and unit[0] == "symbol" else []:
        if isinstance(pin, list) and pin[0] == "pin" and ["number", "11"] == [str(x) for x in next(y for y in pin if isinstance(y, list) and y[0] == "number")[:2]]:
            pin[1] = "tri_state"


def fet(kind, new, footprint, table):
    s = renumber(symbol("Device", kind, new), table)
    prop(s, "Reference")[2], prop(s, "Footprint")[2] = Q("Q"), Q(footprint)
    P.use(s)


SO8 = {"1": ["4"], "2": ["1", "2", "3"], "3": ["5"]}
fet("Q_NMOS_GSD", "IPF067N20NM6", "Package_TO_SOT_SMD:TO-263-7_TabPin4", {"1": ["1"], "2": ["2", "3", "5", "6", "7"], "3": ["4"]})
fet("Q_NMOS_GSD", "TPH1R306PL", "Package_SO:PowerPAK_SO-8_Single", SO8)
fet("Q_PMOS_GSD", "SI7469DP", "Package_SO:PowerPAK_SO-8_Single", SO8)
P.use(symbol("Driver_FET", "UCC21520DW", "UCC21540DW"))
P.use(symbol("Power_Protection", "NUP2105L", "ESD2CAN36DBZRQ1"))
choke = renumber(symbol("Device", "Filter_EMI_CommonMode", "ACT45B-510-2P"), {"1": ["1"], "2": ["4"], "3": ["2"], "4": ["3"]})
prop(choke, "Reference")[2] = Q("FL")
P.use(choke)

I, O, B, W, S = "input", "output", "bidirectional", "power_in", "passive"
P.use(box("FD6288Q", "U", "Package_DFN_QFN:QFN-24-1EP_4x4mm_P0.5mm_EP2.6x2.6mm", [(
    [("22", "HIN1", I), ("1", "LIN1", I), ("23", "HIN2", I), ("2", "LIN2", I), ("24", "HIN3", I), ("3", "LIN3", I), None, ("4", "VCC", W), None, None, ("6,25", "COM", W)],
    [("20", "VB1", S), ("19", "HO1", O), ("18", "VS1", S), ("11", "LO1", O), ("17", "VB2", S), ("16", "HO2", O), ("15", "VS2", S), ("10", "LO2", O),
     ("14", "VB3", S), ("13", "HO3", O), ("12", "VS3", S), ("9", "LO3", O)])], 16, "Three phase gate driver, pins as in the datasheet and on V6.1"))
P.use(box("ACS37800", "U", "Package_SO:SOIC-16W_7.5x10.3mm_P1.27mm", [(
    [("1,2,3,4", "IP+", S), None, ("5,6,7,8", "IP-", S), None, ("16", "VINP", I), ("15", "VINN", I)],
    [("13", "VCC", W), ("12", "SDA", B), ("11", "SCL", I), ("9", "DIO1", B), ("10", "DIO0", S), ("14", "GND", W)])], 16, "Power monitor, I2C version"))
P.use(box("TCAN1462V", "U", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", [(
    [("1", "TXD", I), ("4", "RXD", O), ("8", "STB", I), ("5", "VIO", W)], [("3", "VCC", W), ("7", "CANH", B), ("6", "CANL", B), ("2", "GND", W)])], 14, "CAN transceiver"))
# 30 pins. 31 to 38 are the extra pads of the V6.1 footprint.
P.use(box("TPSM63603", "U", "", [(
    [("3,4,18,19", "VIN", W), None, ("2", "EN/SYNC", I), None, ("1,31,32", "RT", S), None, None, ("24,27", "AGND", W), ("5,6,16,17,28,29", "PGND", W)],
    [("7,8,9,10,12,13,14,15,30,33,34,35,36", "VOUT", S), ("22", "VLDOIN", S), None, ("25", "FB", I), None, ("26", "PG", "open_collector"), None, ("21,37,38", "RBOOT", S), ("20", "CBOOT", S),
     ("23", "VCC", S), ("11", "SW", S)])], 16, "Step down module with inductor, 36 V, 3 A, as on V6.1"))
P.use(box("TPS2553", "U", "Package_TO_SOT_SMD:SOT-23-6", [(
    [("1", "IN", W), None, ("3", "EN", I), None, ("2", "GND", W)], [("6", "OUT", "power_out"), None, ("4", "~{FAULT}", "open_collector"), None, ("5", "ILIM", S)])], 14, "Switch with current limit"))
P.use(box("TPS3823-33", "U", "Package_TO_SOT_SMD:SOT-23-5", [(
    [("5", "VDD", W), ("3", "~{MR}", I), ("4", "WDI", I)], [("1", "~{RESET}", O), None, ("2", "GND", W)])], 14, "Reset at 2.93 V"))
P.use(box("ICM-42688-P", "U", "Package_LGA:LGA-14_3x2.5mm_P0.5mm_LayoutBorder3x4y", [(
    [("12", "CS", I), ("13", "SCLK", I), ("14", "SDI", I), ("1", "SDO", O), ("9", "INT2", O), ("4", "INT1", O)],
    [("8", "VDD", W), ("5", "VDDIO", W), ("6,7,11", "GND", W), ("2", "RESV", "no_connect"), ("3", "RESV", "no_connect"), ("10", "RESV", "no_connect")])], 16, "Motion sensor, connected as on V6.1"))
P.use(box("ADC128S102", "U", "Package_SO:TSSOP-16_4.4x5mm_P0.65mm", [(
    [("4", "IN0", I), ("5", "IN1", I), ("6", "IN2", I), ("7", "IN3", I), ("8", "IN4", I), ("9", "IN5", I), ("10", "IN6", I), ("11", "IN7", I)],
    [("2", "VA", W), ("13", "VD", W), ("1", "~{CS}", I), ("16", "SCLK", I), ("14", "DIN", I), ("15", "DOUT", "tri_state"), ("3", "AGND", W), ("12", "DGND", W)])], 16,
    "ADC, 8 inputs, 12 bit, SPI, 105 C, pins as in the datasheet"))
P.use(box("BMP390L", "U", "", [(
    [("2", "SCK", I), ("4", "SDI", B), ("5", "SDO", I), ("6", "CSB", I), ("7", "INT", O)], [("10", "VDD", W), ("1", "VDDIO", W), None, None, ("3,8,9", "VSS", W)])], 14, "Pressure sensor"))

P.use(box("TMCS1123", "U", "", [(
    [("1", "IN+", S), None, None, None, ("2", "IN-", S)],
    [("8", "VS", W), None, ("9", "VOC", I), ("7", "~{OC}", "open_collector"), ("6", "VOUT", O), ("5", "VREF", O), ("4", "~{ALERT}", "open_collector"), ("10", "NC", S), ("3", "GND", W)])], 16,
    "Insulated current sensor with fast overcurrent output, SOIC-10 DVG 10.3x10.3 mm"))

pins_csv = list(csv.DictReader(open(os.path.join(HERE, "..", "pins.csv"), newline="")))
pads = {r["ball"]: r["pad"] for r in csv.DictReader(open(os.path.join(HERE, "..", "rt1064_pads.csv"), newline=""))}
signal = {r["ball"]: r["signal"] for r in pins_csv}

# Balls that are not I/O, from the V6.1 schematic symbol.
PWR = [("L1,L2,K4", "DCDC_IN", W), ("M1,M2", "DCDC_LP", S), ("J5", "DCDC_SENSE", I), ("K3", "DCDC_PSWITCH", I),
       ("F6,F7,F8,F9,G6,G9,H6,H9,J9", "VDD_SOC_IN", W), ("P12", "VDD_HIGH_IN", W), ("P8", "VDD_HIGH_CAP", S), ("M9", "VDD_SNVS_IN", W), ("M10", "VDD_SNVS_CAP", S),
       ("P10", "NVCC_PLL", S), ("K8", "VDD_USB_CAP", S), ("N14", "VDDA_ADC_3P3", W), ("E6,F5", "NVCC_EMC", W), ("E9,F10,J10", "NVCC_GPIO", W), ("J6", "NVCC_SD0", W), ("K5", "NVCC_SD1", W)]
CTL = [("M7", "POR_B", I), ("M6", "ONOFF", I), ("L6", "WAKEUP", I), ("K7", "PMIC_ON_REQ", O), ("L7", "PMIC_STBY_REQ", O), ("K6", "TEST_MODE", I), ("P11", "XTALI", S), ("N11", "XTALO", S),
       ("N9", "RTC_XTALI", S), ("P9", "RTC_XTALO", S), ("N6", "OTG1_VBUS", S), ("P6", "OTG2_VBUS", S), ("M8", "OTG1_DN", B), ("L8", "OTG1_DP", B), ("N12", "OTG1_CHD_B", S), ("N7", "OTG2_DN", B),
       ("P7", "OTG2_DP", B), ("N13", "CCM_CLK1_P", S), ("P13", "CCM_CLK1_N", S), ("N10", "GPANAIO", S),
       ("N1,N2,K9,A1,A14,B5,B10,E2,E13,G7,G8,H7,H8,J7,J8,K2,K13,L9,N5,N8,P1,P14", "VSS", W)]


def bank(prefix):
    return sorted((b for b in pads if pads[b].startswith(prefix)), key=lambda b: pads[b])


def io(balls):
    l = [(b, pads[b].replace("GPIO_", ""), B) for b in balls]
    k = (len(l) + 1) // 2
    return l[:k], l[k:]


MCU_UNITS = [(PWR, CTL), io(bank("GPIO_EMC")), io(bank("GPIO_AD")), io(bank("GPIO_B0") + bank("GPIO_B1") + bank("GPIO_SD"))]
P.use(box("MIMXRT1064CVJ5B", "U", "", MCU_UNITS, 36, "i.MX RT1064, MAPBGA-196, ball list from the V6.1 schematic"))

R, C, CPOL = "R", "C", "C_Polarized"


# Blocks -----------------------------------------------------------------------------------------------------------
def divider(s, x, y, top, out, bottom="GND", rt="100k", rb="11k", c="1n", rt2=None):
    """top - rt - (rt2) - out - rb - bottom, with a filter capacitor. Returns nothing, output label to the right."""
    r1 = s.v(R, rt, x, y, top=top, fp=R8)
    y1 = y + 3
    if rt2:
        r2 = s.v(R, rt2, x, y + 7, fp=R8)
        s.wire((x, y + 3), (x, y + 4))
        n = "." + out + "_M"
        s.join(n, (r1, r1.bottom), (r2, r2.top))
        s.tag(n, x, y + 3, 1, 0)
        r1, y1 = r2, y + 10
    r3 = s.v(R, rb, x, y1 + 5, bottom=bottom, fp=R8)
    s.wire((x, y1), (x, y1 + 2))
    s.join(out, (r1, r1.bottom), (r3, r3.top))
    e = x
    if c:
        k = s.v(C, c, x + 9, y1 + 5, bottom=bottom, fp=C8)
        s.wire((x, y1 + 1), (x + 9, y1 + 1), (x + 9, y1 + 2))
        s.join(out, (k, k.top))
        e = x + 9
    s.wire((e, y1 + 1), (e + 2, y1 + 1))
    s.tag(out, e + 2, y1 + 1)


def amplifier(s, x, y, plus, minus, out, wired=None, cf="10n C0G", raw=None):
    """INA241A2 with a filter against the inductance of the shunt and one to the ADC. The shunt side ends at x - 20, y -+ 4."""
    a = s.add("INA241A2xD", "INA241A2", x, y, prefix="U", text=((9, -6, "left"), (9, -4.4, "left")) if raw else ((3, -5, "left"), (3, -3.4, "left")))
    s.net(a, {"6": "+3V3A"})
    s.wire((x - 2, y + 6), (x - 2, y + 8))
    s.wire((x, y + 6), (x, y + 7), (x - 2, y + 7))
    s.tag("GND", x - 2, y + 8, 0, 1)
    s.wire((x + 2, y + 6), (x + 2, y + 7), (x + 5, y + 7))
    s.tag("+3V3A", x + 5, y + 7, 1, 0)
    s.join("GND", (a, "2"), (a, "3"))
    s.join("+3V3A", (a, "7"))
    s.intend("GND", a, "4")
    rp = s.h(R, "10R", x - 17, y - 4, fp=R8)
    rn = s.h(R, "10R", x - 17, y + 4, fp=R8)
    cd = s.v(C, cf, x - 11, y, fp=C8)
    for k in (-1, 1):
        s.wire((x - 14, y + 4 * k), (x - 9, y + 4 * k), (x - 9, y + 2 * k), (x - 6, y + 2 * k))
        s.wire((x - 11, y + 4 * k), (x - 11, y + 3 * k))
    s.join("." + out + "_P", (rp, rp.right), (cd, cd.top), (a, "8"))
    s.join("." + out + "_N", (rn, rn.right), (cd, cd.bottom), (a, "1"))
    s.tag("." + out + "_P", x - 9, y - 4, 1, 0)
    s.tag("." + out + "_N", x - 9, y + 4, 1, 0)
    if wired:
        s.join(plus, (rp, rp.left))
        s.join(minus, (rn, rn.left))
    else:
        s.net(rp, {rp.left: plus})
        s.net(rn, {rn.left: minus})
    r = s.h(R, "100R", x + 11, y, fp=R8)
    s.wire((x + 6, y), (x + 8, y))
    s.join(raw or "." + out + "_A", (a, "5"), (r, r.left))
    s.tag(raw or "." + out + "_A", x + 7, y, 0, -1)
    c = s.v(C, "1n C0G", x + 16, y + 4, bottom="GND", fp=C8)
    s.wire((x + 14, y), (x + 18, y))
    s.wire((x + 16, y), (x + 16, y + 1))
    s.join(out, (r, r.right), (c, c.top))
    s.tag(out, x + 18, y)


def snubber(s, x, y, node, values=None):
    """Damping network at a switching node. Without values only the place for it, not fitted."""
    r_, c_ = values or ("4.7R 1W", "1n 250V")
    fit = {} if values else {"dnp": "1"}
    r = s.v(R, r_, x, y, node, fp=R25, **fit)
    c = s.v(C, c_, x, y + 8, bottom="GND", fp=C1206, **fit)
    s.wire((x, y + 3), (x, y + 5))
    s.join("." + node + "_SN", (r, r.bottom), (c, c.top))
    s.tag("." + node + "_SN", x, y + 4)


def clamp(s, x, y, sym, a, b, rail):
    """Two signals held below the rail."""
    d = s.add(sym, sym, x, y, prefix="D", rot=180, text=((2, 2, "left"), (2, 3.8, "left")))
    s.net(d, {"1": a, "2": b, "3": rail}, 2)


def esd(s, x, y, a, b):
    u = s.add("ESD2CAN36DBZRQ1", "ESD2CAN36DBZRQ1", x, y, prefix="D", text=((4, -1, "left"), (4, 1, "left")))
    s.net(u, {"1": a, "2": b, "3": "GND"}, 2)


def gate(s, x, y, drv, name, ron, roff, sym, label):
    """MOSFET at x, y with gate resistor, faster turn-off path and pull-down. The source is wired down to y + 6."""
    q = s.add(sym, sym, x, y, prefix="Q")
    g, d, src = {"IPF067N20NM6": ("1", "4", "23567")}.get(sym, ("4", "5", "123"))
    r1 = s.h(R, ron, x - 14, y, fp=R8)
    di = s.h("MBR0540", "MBR0540", x - 18, y - 7)
    r2 = s.h(R, roff, x - 11, y - 7, fp=R8)
    s.wire((x - 23, y), (x - 17, y))
    s.wire((x - 21, y), (x - 21, y - 7))
    s.wire((x - 15, y - 7), (x - 14, y - 7))
    s.wire((x - 8, y - 7), (x - 8, y))
    s.wire((x - 11, y), (x - 4, y))
    pd = s.v(R, "47k", x - 7, y + 3, fp=R8, text=((-1.6, -0.9, "right"), (-1.6, 0.9, "right")))
    s.wire((x - 7, y + 6), (x + 2, y + 6))
    s.wire((x + 2, y + 4), (x + 2, y + 6))
    s.tag(drv, x - 23, y, -1, 0)
    s.join(drv, (r1, r1.left), (di, "1"))
    s.join("." + name + "_D", (di, "2"), (r2, r2.left))
    s.tag("." + name + "_D", x - 15, y - 7, 0, 1)
    s.join(name, (r1, r1.right), (r2, r2.right), (pd, pd.top), (q, g))
    s.tag(name, x - 6, y)
    s.join(label, (pd, pd.bottom), *((q, n) for n in src))
    return q, d


def half_bridge(s, x, y, vbus, phase, pre, ron, roff, sym, shunt=None, isense=None, reach=5):
    """High side at y, low side at y + 22. Drivers come in on <pre>H and <pre>L."""
    q, d = gate(s, x, y, pre + "_HO", pre + "_HG", ron, roff, sym, phase)
    s.wire((x + 2, y - 4), (x + 2, y - 6))
    s.tag(vbus, x + 2, y - 6, 0, -1)
    s.join(vbus, (q, d))
    q2, d = gate(s, x, y + 22, pre + "_LO", pre + "_LG", ron, roff, sym, pre + "_SRC" if shunt else "GND")
    s.wire((x + 2, y + 6), (x + 2, y + 18))
    s.wire((x + 2, y + 11), (x + reach, y + 11))
    s.tag(phase, x + 5, y + 11)
    s.join(phase, (q2, d))
    if not shunt:
        s.wire((x + 2, y + 28), (x + 2, y + 29))
        s.tag("GND", x + 2, y + 29, 0, 1)
        return
    r = s.v(R, shunt, x + 2, y + 34, bottom="GND", fp=R25, text=((-1.6, -0.9, "right"), (-1.6, 0.9, "right")))
    s.wire((x + 2, y + 28), (x + 2, y + 31))
    s.join(pre + "_SRC", (r, r.top))
    s.tag(pre + "_SRC", x + 2, y + 29, -1, 0)
    # Kelvin connection
    s.wire((x + 2, y + 30), (x + 9, y + 30))
    s.wire((x + 2, y + 37), (x + 7, y + 37), (x + 7, y + 38), (x + 9, y + 38))
    amplifier(s, x + 29, y + 34, pre + "_SRC", "GND", isense, wired=True, cf="47n", raw=isense + "_A" if isense[:2] in ("FP", "SP") else None)


def bootstrap(s, x, y, pre, vb, vs, cap):
    """12 V - resistor - 200 V diode - VB - capacitor - VS."""
    r = s.h(R, "2.2R", x, y, left="+12V", fp=R8)
    d = s.h("US1D", "US1D", x + 8, y, flip=True)
    s.wire((x + 3, y), (x + 5, y))
    s.join("." + pre + "_BD", (r, r.right), (d, "2"))
    s.tag("." + pre + "_BD", x + 4, y, 0, 1)
    c = s.v(C, cap, x + 14, y + 4, bottom=vs, fp=C1206)
    s.wire((x + 11, y), (x + 16, y))
    s.wire((x + 14, y), (x + 14, y + 1))
    s.join(vb, (d, "1"), (c, c.top))
    s.tag(vb, x + 16, y)


def terminal(s, x, y, net, name):
    j = s.add("Conn_01x01", name, x, y, prefix="J", fp=STUD.replace("3.2mm_M3", "4.3mm_M4") if "M4" in name else STUD, text=((2, -0.9, "left"), (2, 0.9, "left")))
    s.net(j, {"1": net}, 2)


def flag(s, x, y, net):
    """Tells the electrical rules check that this net is supplied."""
    P.pwr += 1
    f = s.add("PWR_FLAG", "PWR_FLAG", x, y, ref="#FLG%02d" % P.pwr)
    s.wire((x, y), (x, y + 2))
    s.tag(net, x, y + 2, 0, 1)
    P.flags = getattr(P, "flags", []) + [f.ref]


# 1 Battery side ---------------------------------------------------------------------------------------------------
s = P.sheet("battery", "28 V side: terminals, monitor, main switch")
s.text("28 V terminals and power monitor", 12, 14, 2.5)
terminal(s, 22, 24, "VBAT", "+28 V M4")
terminal(s, 22, 30, "GND", "GND M4")
u = s.add("ACS37800", "ACS37800KMACTR-090B3-I2C", 62, 30, prefix="U")
s.net(u, {"1": "VBAT_SW", "5": "VBAT", "16": "PM_VINP", "15": "GND", "13": "PM_VCC", "12": "I2C2_SDA", "11": "I2C2_SCL", "9": "PM_DIO1", "10": "GND", "14": "GND"}, 2)
for n in "234":
    s.intend("VBAT_SW", u, n)
for n in "678":
    s.intend("VBAT", u, n)
s.text("Counts current to the aircraft as positive, as on V6.1.\nDisplay only, never used for control.", 38, 46)
r = s.v(R, "1M", 100, 24, top="VBAT_SW", fp=R8)
r2 = s.v(R, "6.2k", 100, 32, bottom="GND", fp=R8)
s.wire((100, 27), (100, 29))
s.wire((100, 28), (103, 28))
s.tag("PM_VINP", 103, 28)
s.join("PM_VINP", (r, r.bottom), (r2, r2.top))
s.text("Full scale 40 V", 97, 42)
s.h(R, "10R", 122, 20, left="+3V3", right="PM_VCC", fp=R8)
s.bank(122, 40, [(C, "1u 25V", C8), (C, "100n", C8)], "PM_VCC")
s.v(R, "4.7k", 146, 26, "PM_VCC", "I2C2_SDA", fp=R8)
s.v(R, "4.7k", 158, 26, "PM_VCC", "I2C2_SCL", fp=R8)
s.v(R, "4.7k", 170, 26, "PM_VCC", "PM_DIO1", fp=R8)
s.v("D_Zener", "SMDJ30A", 192, 26, "VBAT", "GND", fp="Diode_SMD:D_SMC")
s.v("D_Zener", "SMDJ30A", 206, 26, "V28", "GND", fp="Diode_SMD:D_SMC")
s.text("Unidirectional, cathode on top. A reversed battery blows\nthe external fuse in the battery cable (needed, 60 A).", 186, 42)

s.text("Main switch: two MOSFETs in parallel per direction, common source", 12, 62, 2.5)
x = 40
for i, (net, yy) in enumerate((("VBAT_SW", 80), ("V28", 80))):
    for k in range(2):
        q = s.add("TPH1R306PL", "TPH1R306PL", x + 72 * i + 36 * k, 80, prefix="Q")
        s.net(q, {"5": net, "1": "SW_MID"}, 2)
        s.intend("SW_MID", q, "2")
        s.intend("SW_MID", q, "3")
        g = s.h(R, "10R", q.x - 7, 80, fp=R8)
        s.join(".SW_G%d" % (2 * i + k + 1), (g, g.right), (q, "4"))
        s.tag(".SW_G%d" % (2 * i + k + 1), q.x - 4, 80, 0, 1)
        s.net(g, {g.left: "SW_GATE"})
u = s.add("LM5060", "LM5060", 60, 116, prefix="U", text=((7, -8, "left"), (7, -6, "left")))
s.net(u, {"1": "SW_SENSE", "9": "SW_OUT", "10": "SW_GATE", "3": "SW_OVP", "4": "SW_UVLO", "5": "MAIN_SW_EN", "6": "GND", "7": "SW_TIMER", "8": None}, 2)
s.net(u, {"2": "VAUX"}, 11)
s.h(R, "6.8k", 92, 102, "VBAT_SW", "SW_SENSE", fp=R8)
s.h(R, "100R", 92, 110, "SW_MID", "SW_OUT", fp=R8)
s.h(R, "2.2M", 92, 118, "SW_GATE", "SW_MID", fp=R8)
r = s.h(R, "1k", 122, 102, "SW_GATE", fp=R8)
c = s.v(C, "220n 100V", 128, 106, bottom="GND", fp=C1206)
s.wire((125, 102), (128, 102), (128, 103))
s.join(".SW_GC", (r, r.right), (c, c.top))
s.tag(".SW_GC", 128, 102)
s.v(C, "1u 25V", 146, 106, "SW_TIMER", "GND", fp=C8)
s.v(C, "100n 100V", 160, 106, "VAUX", "GND", fp=C1206)
s.v(R, "10k", 174, 106, "MAIN_SW_EN", "GND", fp=R8)
divider(s, 192, 100, "V28", "SW_UVLO", rt="100k", rb="14k")
divider(s, 222, 100, "V28", "SW_OVP", rt="180k", rb="11.3k", c="100p")
s.text("Closes only when the firmware asks for it and the 28 V bus is precharged above about 13.6 V, so never into a short or empty bus.\n"
       "Opens above 33.9 V on the 28 V bus, and on a dead short (110 mV across the battery side pair).\n"
       "24 uA into 220 nF raises the gate at 110 V/s. Timer 0.33 s.", 12, 140)

s.text("Precharge of the 28 V bus", 256, 54, 2.5)
X, Y = 280, 100
r1 = s.v(R, "47R 3W", X, 72, "VBAT_SW", fp=R25)
r2 = s.v(R, "47R 3W", X, 80, fp=R25)
s.wire((X, 75), (X, 77))
s.join(".PRE_R", (r1, r1.bottom), (r2, r2.top))
s.tag(".PRE_R", X, 76, 1, 0)
q = s.add("SI7469DP", "SI7469DP", X + 2, Y, prefix="Q", rot=180, text=((-4, -1, "right"), (-4, 1, "right")))
s.wire((X, 83), (X, Y - 4))
r3 = s.v(R, "4.7k", X + 12, Y - 7, fp=R8)
r4 = s.v(R, "10k", X + 12, Y + 7, fp=R8)
s.wire((X, Y - 11), (X + 12, Y - 11), (X + 12, Y - 10))
s.join("PRE_S", (r2, r2.bottom), (q, "1"), (q, "2"), (q, "3"), (r3, r3.top))
s.tag("PRE_S", X + 12, Y - 11)
s.wire((X + 6, Y), (X + 12, Y))
s.wire((X + 12, Y - 4), (X + 12, Y + 4))
s.join("PRE_G", (q, "4"), (r3, r3.bottom), (r4, r4.top))
s.tag("PRE_G", X + 12, Y + 1)
t = s.add("BC846", "BC846B", X + 10, Y + 16, prefix="Q")
s.wire((X + 12, Y + 10), (X + 12, Y + 12))
s.join(".PRE_C", (r4, r4.bottom), (t, "3"))
s.tag(".PRE_C", X + 12, Y + 11)
s.net(t, {"2": "GND"})
r5 = s.h(R, "4.7k", X - 12, Y + 16, "PRECHARGE", fp=R8)
r6 = s.v(R, "10k", X - 2, Y + 21, bottom="GND", fp=R8)
s.wire((X - 9, Y + 16), (X + 6, Y + 16))
s.wire((X - 2, Y + 16), (X - 2, Y + 18))
s.join("PRE_B", (r5, r5.right), (r6, r6.top), (t, "1"))
s.tag("PRE_B", X - 8, Y + 16)
d = s.h("SS110", "SS110", X - 14, Y + 7, "V28")
s.wire((X, Y + 4), (X, Y + 7), (X - 11, Y + 7))
s.join("PRE_D", (q, "5"), (d, d.right))
s.tag("PRE_D", X - 10, Y + 7)
s.text("Charges about 4 mF in 1.5 s, at most 0.35 A.\nSwitch it off after 3 s at the latest: if V_28 has not\nfollowed the battery by then, the bus has a short.", 256, 137)

s.text("Auxiliary feed: from the battery or from the 28 V bus, whichever is higher", 12, 152, 2.5)
s.h("SS110", "SS110", 40, 162, "VBAT_SW", "VAUX_D", flip=True)
s.h("SS110", "SS110", 40, 170, "V28", "VAUX_D", flip=True)
s.h(R, "2.2R 1W", 40, 178, "VAUX_D", "VAUX", fp=R25)
s.v("D_Zener", "SMDJ30A", 132, 168, "VAUX", "GND", fp="Diode_SMD:D_SMC")
s.bank(76, 168, [(C, "4.7u 100V", C10)] * 3 + [(CPOL, "100u 63V", "Capacitor_THT:CP_Radial_D10.0mm_P5.00mm")], "VAUX", step=12)
s.text("The processor and the gate supply stay alive when the battery is disconnected.\nResistor and SMDJ30A hold VAUX below 40 V, even if a converter MOSFET fails as a short.", 12, 186)
s.text("Bulk capacitors of the 28 V bus, and its voltage divider", 150, 152, 2.5)
s.bank(160, 168, [(CPOL, "470u 50V", CP)] * 5, "V28", step=13)
divider(s, 246, 162, "V28", "V_28", rt="100k", rb="7.68k")
for i, n in enumerate(("VBAT", "GND", "VAUX", "V28", "PM_VCC")):
    flag(s, 250 + 12 * i, 24, n)

# 2 Converter ------------------------------------------------------------------------------------------------------
s = P.sheet("converter", "Two-phase converter, 100 V to 28 V")
for i, x in ((1, 14), (2, 172)):
    p = "BK%d" % i
    s.text("Phase %d, 80 kHz%s" % (i, ", shifted by half a period" if i == 2 else ""), x, 12, 2.5)
    u = s.add("UCC21540DW", "UCC21540DW", x + 22, 36, prefix="U")
    s.net(u, {"1": p + "_INA", "2": p + "_INB", "5": "GND", "6": p + "_DT", "4": "GND", "3": "+3V3", "16": p + "_VB", "15": p + "_HO", "14": p + "_SW",
              "11": "+12V", "10": p + "_LO", "9": "GND"}, 2)
    s.intend("+3V3", u, "8")
    for n in ("7", "12", "13"):
        P.open.add((u.ref, n))
    s.h(R, "51R", x + 12, 56, "BK_H%d" % i, p + "_INA", fp=R8)
    s.h(R, "51R", x + 12, 62, "BK_L%d" % i, p + "_INB", fp=R8)
    s.v(R, "10k", x + 32, 60, "BK_H%d" % i, "GND", fp=R8)
    s.v(R, "10k", x + 44, 60, "BK_L%d" % i, "GND", fp=R8)
    s.v(R, "20k", x + 6, 76, p + "_DT", "GND", fp=R8)
    s.v(C, "1n", x + 18, 76, p + "_DT", "GND", fp=C8)
    s.text("200 ns", x + 2, 85)
    s.bank(x + 32, 76, [(C, "100n", C8), (C, "1u 25V", C8)], "+3V3", step=11)
    s.bank(x + 6, 94, [(C, "1u 25V", C8), (C, "10u 25V", C1206)], "+12V", step=11)
    bootstrap(s, x + 34, 92, p, p + "_VB", p + "_SW", "10u 25V")
    half_bridge(s, x + 94, 30, "VBUS", p + "_SW", p, "10R", "1R", "IPF067N20NM6", reach=17)
    l = s.h("L", "22u AGP4233-223ME", x + 114, 41, fp="")
    s.join(p + "_SW", (l, l.left))
    r = s.h(R, "1m 3W", x + 130, 41, fp=R25)
    s.wire((x + 117, 41), (x + 127, 41))
    s.wire((x + 133, 41), (x + 136, 41), (x + 136, 40))
    s.tag("V28", x + 136, 40, 0, -1)
    s.join(p + "_L", (l, l.right), (r, r.left))
    s.join("V28", (r, r.right))
    s.tag(p + "_L", x + 121, 41, 0, -1)
    amplifier(s, x + 92, 100, p + "_L", "V28", "BK_I%d" % i)
    snubber(s, x + 114, 78, p + "_SW", ("4.7R 3W", "2.2n 250V C0G"))
    s.text("Damping: 1.8 W at 100 V.\nTune by measurement", x + 122, 84)
    s.v(C, "100p C0G", x + 56, 76, p + "_INA", "GND", fp=C8)
    s.v(C, "100p C0G", x + 68, 76, p + "_INB", "GND", fp=C8)
s.text("100 V bus: half of the ceramics directly at each phase", 14, 114, 2.5)
s.bank(20, 126, [(C, "2.2u 250V", C2220)] * 10, "VBUS", step=13)
s.bank(178, 126, [(C, "2.2u 250V", C2220)] * 10, "VBUS", step=13)
s.bank(20, 148, [(CPOL, "220u 160V", "Capacitor_THT:CP_Radial_D18.0mm_P7.50mm")] * 2, "VBUS", step=16)
s.v("D_Zener", "SMDJ120A", 56, 148, "VBUS", "GND", fp="Diode_SMD:D_SMC")
divider(s, 80, 142, "VBUS", "V_BUS", rt="49.9k", rt2="49.9k", rb="2.2k")
s.text("V_BUS: 3.3 V = 153 V", 74, 172)
s.text("28 V bus: ceramics at the converter output", 118, 140, 2.5)
s.bank(124, 152, [(C, "10u 50V", C10)] * 12, "V28", step=13)
s.bank(124, 170, [(C, "100n", C8)] * 2, "+3V3A", step=13)
s.text("Generating: current to the 28 V bus is positive at BK_I1 and BK_I2.\nStarting: both high sides stay on, the battery feeds the 100 V bus through the inductors. The bootstrap capacitors then need\n"
       "short low side pulses (about 2 us each millisecond).\nThe dividers discharge the 100 V bus in about two minutes. Wait and measure before touching it.\n"
       "Pin 2 of each MOSFET is only for the return of its gate driver. The load current uses pins 3, 5, 6 and 7.", 14, 190)
flag(s, 200, 166, "VBUS")
for i, n in enumerate(("BK1_VB", "BK1_SW", "BK2_VB", "BK2_SW")):
    flag(s, 214 + 10 * i, 166, n)


# 3-5 Motor bridges ------------------------------------------------------------------------------------------------
def supply_sensor(s, x, y, m, vin, vout, rt, rb):
    """Current in the plus supply of a bridge. The only place where a motor wire touching the engine shows up at once."""
    u = s.add("TMCS1123", "TMCS1123B1AQDVGR", x, y, prefix="U")
    s.net(u, {"1": vin, "2": vout, "8": "+3V3", "9": m + "_GLIM", "7": "TRIP_" + m, "6": None, "5": None, "4": "GND", "10": "GND", "3": "GND"}, 2)
    s.v(C, "100n", x - 14, y + 23, "+3V3", "GND", fp=C8)
    divider(s, x + 4, y + 17, "+3V3A", m + "_GLIM", rt=rt, rb=rb, c="10n")


def motor(name, title, m, sym, vbus, ron, roff, shunt, boot, notes, damping=None):
    s = P.sheet(name, title)
    s.text("Gate driver", 12, 12, 2.5)
    u = s.add("FD6288Q", "FD6288Q", 40, 32, prefix="U")
    t = {"4": "+12V", "6": "GND"}
    for k, ph in enumerate("UVW"):
        t.update({("22", "23", "24")[k]: "%s_H%s_R" % (m, ph), ("1", "2", "3")[k]: "%s_L%s_R" % (m, ph)})
        p = "%s%s" % (m, ph)
        t.update({("20", "17", "14")[k]: p + "_VB", ("19", "16", "13")[k]: p + "_HO", ("18", "15", "12")[k]: "%s_%s" % (m, ph), ("11", "10", "9")[k]: p + "_LO"})
    s.net(u, t, 2)
    s.intend("GND", u, "25")
    s.text("Inputs", 74, 12, 2.5)
    for k, ph in enumerate("UVW"):
        for j, hl in enumerate("HL"):
            n, y = "%s_%s%s" % (m, hl, ph), 18 + 8 * k
            s.h(R, "51R", 90 + 66 * j, y, n, n + "_R", fp=R8)
            s.v(R, "10k", 14 + 16 * (2 * k + j), 56, n, "GND", fp=R8)
            s.v(C, "100p C0G", 116 + 16 * (2 * k + j), 56, n + "_R", "GND", fp=C8)
    s.text("Bootstrap", 218, 12, 2.5)
    for k, ph in enumerate("UVW"):
        p = "%s%s" % (m, ph)
        bootstrap(s, 232, 20 + 13 * k, p, p + "_VB", "%s_%s" % (m, ph), boot)
    s.text("Driver supply", 272, 12, 2.5)
    s.bank(278, 24, [(C, "100n", C8), (C, "1u 25V", C8), (C, "10u 25V", C1206)], "+12V", step=11)
    s.bank(278, 44, [(C, "100n", C8)] * 3, "+3V3A", step=11)
    for k, ph in enumerate("UVW"):
        x = 46 + 100 * k
        s.text("Phase " + ph, x - 30, 64, 2.5)
        half_bridge(s, x, 80, vbus, "%s_%s" % (m, ph), "%s%s" % (m, ph), ron, roff, sym, shunt, "%s_I%s" % (m, ph))
        snubber(s, x + 50, 82, "%s_%s" % (m, ph), damping)
        terminal(s, x + 26, 96, "%s_%s" % (m, ph), "%s %s M3" % (name.capitalize(), ph))
    s.text(notes, 12, 205)
    return s


s = motor("starter", "Starter and generator bridge, 100 V bus", "ST", "IPF067N20NM6", "ST_VP", "10R", "2.2R", "1m 3W", "2.2u 25V",
          "Range +-82 A. Hardware trip about 67 A.\nShorting the generator with the three low sides\nalso trips this limit. The firmware has to ignore\nTRIP_ST while it does so.\nPhase touching the engine: supply current above about 130 A trips the same line.\nPin 2 of the high sides is only for the return\nof the gate driver, the current uses 3, 5, 6, 7.")
s.bank(90, 142, [(C, "2.2u 250V", C2220)] * 6, "ST_VP", step=13)
s.text("One pair of ceramics at each phase", 88, 154)
for k, ph in enumerate("UVW"):
    divider(s, 176 + 32 * k, 142, "ST_" + ph, "ST_V" + ph, rt="49.9k", rt2="49.9k", rb="2.2k", c="100p C0G")
s.text("Phase voltages, 3.3 V = 153 V. For ESC mode and to catch the turning generator.", 172, 172)
supply_sensor(s, 40, 150, "ST", "VBUS", "ST_VP", "3.3k", "2.2k")

for name, title, m in (("pump", "Fuel and oil pump bridge, 28 V bus", "FP"), ("separator", "Separator bridge, 28 V bus", "SP")):
    s = motor(name, title, m, "TPH1R306PL", m + "_VP", "33R", "1R", "2m 3W", "1u 25V",
              "Range +-41 A. Hardware trip about 33 A.\nThe fuses are the last barrier against fire,\nthe hardware trip acts first.\nPhase touching the engine: supply current above about 59 A trips the same line.", ("2.2R 1W", "4.7n 100V C0G"))
    for i in range(3):
        s.v("Fuse", "7A", 90 + 12 * i, 142, "V28", m + "_VM", fp="Fuse:Fuse_1206_3216Metric")
    s.text("Replace with the 6125 footprint of V6.1", 86, 154)
    s.bank(134, 142, [(C, "10u 50V", C10)] * 6, m + "_VP", step=13)
    s.bank(212, 142, [(CPOL, "470u 50V", CP)], m + "_VM")
    s.text("At least one pair of ceramics at each phase", 130, 154)
    divider(s, 238, 136, m + "_VM", "FUSE_" + m, rt="100k", rb="16k", c="10n")
    s.text("Fuse check, reads high above 17 V", 232, 154)
    for k, ph in enumerate("UVW"):
        divider(s, 96 + 32 * k, 168, "%s_%s" % (m, ph), "%s_V%s" % (m, ph), rt="33k", rb="2.2k", c="100p C0G")
        y, pin = 172 + 8 * k, "%s_ADC_%s" % (m, ph)
        s.h(R, "0R", 228, y, "%s_I%s" % (m, ph), pin, fp=R8)
        s.h(R, "0R", 265, y, "%s_V%s" % (m, ph), pin, fp=R8, dnp="1")
        s.h(R, "1k", 300, y, "%s_I%s_A" % (m, ph), m + "_ISUM", fp=R8)
    s.v(C, "1n C0G", 200, 176, m + "_ISUM", "GND", fp=C8)
    s.text("Phase voltages for ESC mode, 3.3 V = 53 V", 90, 159)
    s.text("FOC or ESC: fit only one of the two groups", 214, 162, 2)
    s.text("FOC: fitted", 220, 167)
    s.text("ESC: not fitted", 257, 167)
    s.text("Mean current, for ESC", 287, 167)
    s.text("The hardware trip sees the currents in both cases.", 214, 195)
    supply_sensor(s, 40, 150, m, m + "_VM", m + "_VP", "10k", "2.2k")

# 6 Hardware trip --------------------------------------------------------------------------------------------------
s = P.sheet("trip", "Hardware trip, works without any code")
s.text("Open-drain outputs: low means fault. Signals above a limit go to the inverting input, signals below a limit to the other one.\n"
       "The comparators run from 5 V because their inputs only work up to about 0.8 V below the supply.", 12, 16)
CMP = [(("5", "4", "2"), ("7", "6", "1"), ("11", "10", "13"), ("9", "8", "14"))]
LIST = [("LIM_ST", "ST_IU", "TRIP_ST"), ("LIM_ST", "ST_IV", "TRIP_ST"), ("LIM_ST", "ST_IW", "TRIP_ST"), ("LIM_V", "V_BUS", "TRIP_OV"),
        ("LIM_FP", "FP_IU", "TRIP_FP"), ("LIM_FP", "FP_IV", "TRIP_FP"), ("LIM_FP", "FP_IW", "TRIP_FP"), ("LIM_V", "V_28", "TRIP_OV"),
        ("LIM_FP", "SP_IU", "TRIP_SP"), ("LIM_FP", "SP_IV", "TRIP_SP"), ("LIM_FP", "SP_IW", "TRIP_SP"), ("V_12_LIM", "LIM_V", "TRIP_12V"),
        ("LIM_BK", "BK_I1", "TRIP_BK"), ("LIM_BK", "BK_I2", "TRIP_BK"), ("BK_I1", "LIM_REV", "TRIP_REV"), ("BK_I2", "LIM_REV", "TRIP_REV")]
for c in range(4):
    x = 34 + 66 * c
    ref = "U%d%02d" % (s.n, c + 1)
    for k in range(4):
        plus, minus, out = LIST[4 * c + k]
        u = s.add("LMV339", "LMV339", x, 40 + 18 * k, unit=k + 1, ref=ref, fp="Package_SO:SOIC-14_3.9x8.7mm_P1.27mm", text=((-2, -5, "left"), (-2, 5, "left")))
        a, b, o = CMP[0][k]
        s.net(u, {a: plus, b: minus, o: out}, 3)
    u = s.add("LMV339", "LMV339", x, 116, unit=5, ref=ref, fp="Package_SO:SOIC-14_3.9x8.7mm_P1.27mm", text=((1, -1, "left"), (1, 1, "left")))
    s.net(u, {"3": "+5V", "12": "GND"})
    s.v(C, "100n", x + 16, 116, "+5V", "GND", fp=C8)
s.text("Pull-ups and noise filters", 12, 134, 2.5)
for k, n in enumerate(("TRIP_ST", "TRIP_FP", "TRIP_SP", "TRIP_BK", "TRIP_REV", "TRIP_OV", "TRIP_12V")):
    s.v(R, "2.2k", 20 + 14 * k, 146, "+3V3", n, fp=R8)
    s.v(C, "100p C0G", 134 + 14 * k, 146, n, "GND", fp=C8)
s.text("Limits, from the same 3.3 V as the amplifiers", 12, 166, 2.5)
for k, (n, rt, note) in enumerate((("LIM_ST", "1k", "3.0 V = 67 A"), ("LIM_FP", "1k", "3.0 V = 33 A"), ("LIM_BK", "4.75k", "2.24 V = 29 A"),
                                  ("LIM_REV", "11.3k", "1.55 V = -5 A"), ("LIM_V", "4.02k", "2.35 V: 109 V, 33 V"))):
    divider(s, 20 + 34 * k, 176, "+3V3A", n, rt=rt, rb="10k", c="100n")
    s.text(note, 16 + 34 * k, 194)
divider(s, 194, 176, "+12V", "V_12_LIM", rt="33k", rb="10k")
s.text("Trips below 10.1 V", 190, 194)

# 7 Supplies -------------------------------------------------------------------------------------------------------
s = P.sheet("supply", "Auxiliary supplies: 12 V, 5 V, 3.3 V from VAUX")


def module(s, x, y, out, name, en, pg, rt, rfb, title, cout):
    s.text(title + ", 3 A", x, y - 22, 2.5)
    u = s.add("TPSM63603", "TPSM63603RDHR", x + 28, y, prefix="U")
    s.net(u, {"3": "VAUX", "2": en, "1": name + "_RT", "24": "GND", "5": "GND", "7": out, "22": out, "25": name + "_FB", "26": pg,
              "21": name + "_BOOT", "20": name + "_BOOT", "23": name + "_VCC", "11": None}, 2)
    for net, extra in (("VAUX", "4,18,19"), (name + "_RT", "31,32"), ("GND", "27,6,16,17,28,29"), (out, "8,9,10,12,13,14,15,30,33,34,35,36"), (name + "_BOOT", "37,38")):
        for n in extra.split(","):
            s.intend(net, u, n)
    s.bank(x + 4, y + 24, [(C, "4.7u 100V", C10)] * 2, "VAUX", step=12)
    s.v(R, rt, x + 34, y + 24, name + "_RT", "GND", fp=R8)
    s.v(C, "1u 25V", x + 46, y + 24, name + "_VCC", "GND", fp=C8)
    divider(s, x + 64, y - 6, out, name + "_FB", rt=rfb, rb="10k", c=None)
    s.bank(x + 84, y, [(C, "22u 25V", C10)] * cout, out, step=12)


module(s, 12, 40, "+12V", "B12", "GATE_12V_EN", "PG_12V", "6.34k", "110k", "12 V for the gate drivers", 2)
module(s, 170, 40, "+5V", "B5", "B5_EN", "PG_5V", "13k", "40.2k", "5 V", 3)
module(s, 12, 108, "+3V3", "B3", "B3_EN", "PG_3V3", "16.5k", "23.2k", "3.3 V for the processor", 3)
s.text("The module of V6.1 (TPSM63603), adjustable version for all three. Resistors from the tables 7-1 and 7-4 of its datasheet.\n"
       "Its input takes 36 V, at most 40 V for a moment. VAUX is limited to that on the sheet battery.", 12, 150)
divider(s, 176, 96, "VAUX", "B5_EN", rt="100k", rb="13k", c="10n")
s.text("Starts at 11 V", 172, 116)
s.v(R, "10k", 214, 100, "GATE_12V_EN", "GND", fp=R8)
s.text("No gate supply before\nthe firmware is running", 208, 116)
r = s.h(R, "10k", 252, 98, "PMIC_ON", "B3_EN", fp=R8)
s.v(R, "100k", 268, 104, "B3_EN", "GND", fp=R8)
s.v(C, "220n", 280, 104, "B3_EN", "GND", fp=C8)
s.text("The processor switches its own 3.3 V on,\nafter VDD_SNVS is there (as on V6.1).", 240, 118)
s.text("Always-on 3.3 V for the clock domain", 176, 130, 2.5)
u = s.add("AP2112K-3.3", "AP2112K-3.3", 196, 144, prefix="U", text=((-4, -5.4, "left"), (-4, -3.8, "left")))
s.net(u, {"1": "+5V", "3": "+5V", "2": "GND", "5": "+3V3_SNVS"}, 2)
P.open.add((u.ref, "4"))
s.bank(216, 146, [(C, "1u 25V", C8), (C, "100n", C8)], "+5V", step=11)
s.bank(244, 146, [(C, "4.7u 16V", C8), (C, "100n", C8)], "+3V3_SNVS", step=11)
s.text("Analog 3.3 V", 12, 168, 2.5)
s.h("FerriteBead", "600R 1A", 24, 178, "+3V3", "+3V3A", fp="Inductor_SMD:L_0805_2012Metric")
s.bank(44, 180, [(C, "10u 16V", C8), (C, "1u 25V", C8), (C, "100n", C8)], "+3V3A", step=11)
s.text("Power good and indicators", 92, 168, 2.5)
for k, n in enumerate(("PG_12V", "PG_5V", "PG_3V3")):
    s.v(R, "10k", 98 + 12 * k, 180, "+3V3", n, fp=R8)
for k, (n, rv) in enumerate((("+12V", "4.7k"), ("+5V", "1.5k"), ("+3V3", "680R"), ("LED", "680R"))):
    d = s.v("LED", ("12V", "5V", "3V3", "RUN")[k], 146 + 16 * k, 178, n, flip=True, prefix="D", fp="LED_SMD:LED_1206_3216Metric")
    r = s.v(R, rv, 146 + 16 * k, 186, bottom="GND", fp=R8)
    s.wire((d.x, 181), (d.x, 183))
    s.join(".LED_%d" % k, (d, d.bottom), (r, r.top))
    s.tag(".LED_%d" % k, d.x, 182)
for i, n in enumerate(("+12V", "+5V", "+3V3", "+3V3A")):
    flag(s, 230 + 10 * i, 176, n)

s.text("Test points", 12, 197, 2.5)
for k, n in enumerate(("GND", "GND", "VAUX", "V28", "VBUS", "+12V", "+5V", "+3V3", "+3V3A", "+1V1", "+3V3_SNVS", "POR_B", "TRIP_ST", "TRIP_FP", "TRIP_SP", "TRIP_BK", "TRIP_REV", "TRIP_OV", "TRIP_12V")):
    p = s.add("TestPoint", "TP", 16 + 11 * k, 206, prefix="TP", fp="TestPoint:TestPoint_Pad_D1.5mm", text=((1, -3, "left"), (1, -1.4, "left")))
    s.net(p, {"1": n}, 2)

# 8, 9 Processor ---------------------------------------------------------------------------------------------------
MCU = "U800"


def mcu_unit(s, k, x, y, nets):
    u = s.add("MIMXRT1064CVJ5B", "MIMXRT1064CVJ5B", x, y, unit=k, ref=MCU)
    t = {}
    for lst in MCU_UNITS[k - 1]:
        for num, name, _ in lst:
            first, *rest = num.split(",")
            t[first] = nets(first, name)
            for n in rest:
                s.intend(t[first], u, n)
    s.net(u, t, 2)


s = P.sheet("mcu_power", "Processor: supply, clocks, reset, boot")
GNDA = {"DCDC_IN": "+3V3", "DCDC_LP": "MCU_LP", "DCDC_SENSE": "+1V1", "DCDC_PSWITCH": "MCU_PSW", "VDD_SOC_IN": "+1V1", "VDD_HIGH_IN": "+3V3", "VDD_HIGH_CAP": "MCU_VHIGH",
        "VDD_SNVS_IN": "+3V3_SNVS", "VDD_SNVS_CAP": "MCU_VSNVS", "NVCC_PLL": "MCU_VPLL", "VDD_USB_CAP": "MCU_VUSB", "VDDA_ADC_3P3": "+3V3A", "NVCC_EMC": "+3V3", "NVCC_GPIO": "+3V3",
        "NVCC_SD0": "+3V3", "NVCC_SD1": "+3V3", "POR_B": "POR_B", "ONOFF": None, "WAKEUP": None, "PMIC_ON_REQ": "PMIC_ON", "PMIC_STBY_REQ": None, "TEST_MODE": "GND", "XTALI": "XTALI",
        "XTALO": "XTALO", "RTC_XTALI": "RTC_I", "RTC_XTALO": "RTC_O", "OTG1_VBUS": "MCU_VBUS", "OTG2_VBUS": "MCU_VBUS", "OTG1_DN": None, "OTG1_DP": None, "OTG1_CHD_B": None,
        "OTG2_DN": None, "OTG2_DP": None, "CCM_CLK1_P": None, "CCM_CLK1_N": None, "GPANAIO": None, "VSS": "GND"}
mcu_unit(s, 1, 60, 40, lambda b, n: GNDA[n])
s.text("3.3 V", 118, 12, 2.5)
s.bank(124, 22, [(C, "4.7u 16V", C8)] * 4 + [(C, "1u 25V", C8)] + [(C, "220n", C8)] * 5 + [(C, "100n", C8)] * 5, "+3V3", step=12)
s.text("Core supply, made by the converter inside the RT1064", 118, 36, 2.5)
l = s.h("L", "4.7u VLCF5028T-4R7N1R5-2", 130, 46, "MCU_LP", "+1V1", fp="Inductor_SMD:L_TDK_VLF10040")
s.bank(152, 48, [(C, "22u 16V", C1206), (C, "33u 6.3V", C10)] + [(C, "220n", C8)] * 7, "+1V1", step=13)
s.h(R, "30k", 130, 62, "+3V3", "MCU_PSW", fp=R8)
s.v(C, "220n", 146, 66, "MCU_PSW", "GND", fp=C8)
s.text("Internal regulators", 160, 58, 2.5)
s.bank(166, 75, [(C, "4.7u 16V", C8), (C, "220n", C8)], "MCU_VHIGH", step=11)
s.bank(196, 75, [(C, "4.7u 16V", C8), (C, "220n", C8)], "MCU_VPLL", step=11)
s.v(C, "220n", 226, 75, "MCU_VSNVS", "GND", fp=C8)
s.v(C, "100n", 240, 75, "MCU_VUSB", "GND", fp=C8)
s.bank(254, 75, [(C, "220n", C8), (C, "100n", C8)], "+3V3_SNVS", step=11)
s.bank(282, 75, [(C, "1u 25V", C8), (C, "100n", C8)], "+3V3A", step=11)
s.text("Clocks", 118, 88, 2.5)
y = s.add("Crystal_GND24", "24 MHz CX3225CA24000D0HSSCC", 134, 98, prefix="Y", fp="Crystal:Crystal_SMD_3225-4Pin_3.2x2.5mm", text=((-9, 8, "left"), (-9, 9.8, "left")))
s.net(y, {"1": "XTALO", "3": "XTALI", "2": "GND", "4": "GND"}, 2)
s.v(C, "4.7p", 156, 98, "XTALO", "GND", fp=C8)
s.v(C, "4.7p", 168, 98, "XTALI", "GND", fp=C8)
s.h(R, "2.2M", 160, 110, "XTALI", "GND", fp=R8)
y = s.add("Crystal", "32.768 kHz CC7V-T1A 7pF", 196, 98, prefix="Y", fp="Crystal:Crystal_SMD_3215-2Pin_3.2x1.5mm", text=((-9, 4, "left"), (-9, 5.8, "left")))
s.net(y, {"1": "RTC_O", "2": "RTC_I"}, 2)
s.v(C, "10p", 216, 98, "RTC_I", "GND", fp=C8)
s.v(C, "10p", 228, 98, "RTC_O", "GND", fp=C8)
s.h(R, "100R", 254, 98, "+3V3", "MCU_VBUS", fp=R8)
s.text("Reset and watchdog", 12, 116, 2.5)
u = s.add("TPS3823-33", "TPS3823-33", 34, 128, prefix="U")
s.net(u, {"5": "+3V3", "3": "WDOG_B", "4": None, "1": "RST_OUT", "2": "GND"}, 2)
s.v(C, "100n", 60, 130, "+3V3", "GND", fp=C8)
s.v(R, "10k", 72, 130, "+3V3", "WDOG_B", fp=R8)
s.h(R, "1k", 90, 128, "RST_OUT", "POR_B", fp=R8)
s.v(C, "100n", 106, 130, "POR_B", "GND", fp=C8)
s.text("Below 2.93 V, or when the firmware stops feeding its watchdog, the processor restarts. All bridges, the fuel valve and the igniter\n"
       "are off during a restart, because their inputs are pulled down.", 12, 150)
s.text("Programming and boot mode", 12, 158, 2.5)
j = s.add("Conn_01x06", "Programming, pins as on V6.1", 30, 168, prefix="J", fp="Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical", text=((-2, -7, "left"), (-2, 10, "left")), mirror=False)
s.net(j, {"1": "SWDIO", "2": "SWDCLK", "3": "BOOT0", "4": "GND", "5": "DBG_TX", "6": "DBG_RX"}, 3)
q = s.add("2N7002", "2N7002", 70, 170, prefix="Q")
s.net(q, {"3": "BOOT1", "2": "GND"})
r = s.h(R, "10k", 60, 170, "BOOT0", fp=R8)
s.wire((63, 170), (66, 170))
s.join(".BOOT_G", (r, r.right), (q, "1"))
s.tag(".BOOT_G", 64, 170, 0, 1)
s.v(R, "10k", 90, 170, "BOOT0", "GND", fp=R8)
s.v(R, "10k", 104, 170, "+3V3", "BOOT1", fp=R8)
s.v(R, "10k", 118, 170, "+3V3", "SWDIO", fp=R8)
s.v(R, "10k", 132, 170, "+3V3", "SWDCLK", fp=R8)
s.text("BOOT0 open: starts the firmware. BOOT0 to 3.3 V: loads by the serial line.", 12, 188)
s.text("Boot settings: all 0, as on V6.1", 150, 156, 2.5)
for k in range(12):
    s.v(R, "10k", 156 + 13 * k, 170, "CFG%d" % k, "GND", fp=R8)
s.v(R, "10k", 268, 130, "JTAG_MOD", "GND", fp=R8)
s.v(R, "10k", 282, 130, "+3V3", "JTAG_TRST", fp=R8)
flag(s, 310, 100, "+1V1")

s = P.sheet("mcu_io", "Processor: signals (from hardware/v7/pins.csv)")
FIX = {"F11": "BOOT0", "G14": "BOOT1", "F13": "JTAG_MOD", "G10": "JTAG_TRST"}
FIX.update({b: "CFG%d" % (int(pads[b][-2:]) - 4) for b in pads if pads[b].startswith("GPIO_B0") and int(pads[b][-2:]) >= 4})
assert not set(FIX) & set(signal)
for k, x in ((2, 56), (3, 160), (4, 264)):
    mcu_unit(s, k, x, 60, lambda b, n: signal.get(b) or FIX.get(b))

# 10 Analog --------------------------------------------------------------------------------------------------------
s = P.sheet("analog", "Sensors and memory")
s.text("Slow signals: ADC with SPI", 12, 12, 2.5)
u = s.add("ADC128S102", "ADC128S102CIMT", 44, 34, prefix="U")
SLOW = ("T_STARTER", "T_CONV", "T_PUMP", "THROTTLE_S", "FUEL_P_S", "GND", "MON_12V", "MON_5V")
s.net(u, dict(zip(("4", "5", "6", "7", "8", "9", "10", "11"), SLOW)), 2)
s.net(u, {"2": "+3V3A", "13": "+3V3A", "1": "ADC_CS", "16": "SPI2_SCK", "14": "SPI2_MOSI", "15": "SPI2_MISO", "3": "GND", "12": "GND"}, 2)
s.bank(20, 62, [(C, "1u 25V", C8), (C, "100n", C8), (C, "100n", C8)], "+3V3A", step=11)
s.v(R, "10k", 64, 62, "+3V3", "ADC_CS", fp=R8)


def ntc(s, x, y, net, place):
    r = s.v(R, "10k", x, y, "+3V3A", fp=R8)
    t = s.v("Thermistor_NTC", "10k NTC", x, y + 10, bottom="GND", prefix="TH", fp=C6.replace("Capacitor", "Resistor").replace("C_0603", "R_0603"))
    c = s.v(C, "100n", x + 12, y + 10, bottom="GND", fp=C8)
    s.wire((x, y + 3), (x, y + 7))
    s.wire((x, y + 5), (x + 12, y + 5), (x + 12, y + 7))
    s.wire((x + 12, y + 5), (x + 14, y + 5))
    s.join(net, (r, r.bottom), (t, t.top), (c, c.top))
    s.tag(net, x + 14, y + 5)
    s.text(place, x - 4, y + 20)


ntc(s, 86, 20, "T_STARTER", "At the starter MOSFETs")
ntc(s, 126, 20, "T_CONV", "At the converter MOSFETs")
ntc(s, 166, 20, "T_PUMP", "At the pump MOSFETs")
divider(s, 206, 20, "+12V", "MON_12V", rt="39k", rb="10k", c="100n")
divider(s, 238, 20, "P5V_SENS", "MON_5V", rt="10k", rb="10k", c="100n")
s.text("Connector to the engine sensors", 12, 78, 2.5)
j = s.add("Conn_01x08", "Sensors", 26, 92, prefix="J", fp="Connector_JST:JST_XH_B8B-XH-A_1x08_P2.50mm_Vertical", text=((-2, -9, "left"), (-2, 11.5, "left")))
s.net(j, {"1": "TC_P", "2": "TC_N", "3": "RTD_F", "4": "RTD_P", "5": "RTD_N", "6": "FUEL_P", "7": "P5V_SENS", "8": "GND"}, 3)
d = s.h("SS110", "SS110", 54, 85, "+5V", flip=True)
f = s.h("Polyfuse", "0.1A 60V", 63, 85, right="P5V_SENS", prefix="F", fp="Fuse:Fuse_1812_4532Metric")
s.wire((57, 85), (60, 85))
s.join(".P5V_D", (d, d.right), (f, f.left))
s.tag(".P5V_D", 58, 85, 0, 1)
s.v(C, "100n 100V", 76, 100, "P5V_SENS", "GND", fp=C1206)
divider(s, 92, 84, "FUEL_P", "FUEL_P_S", rt="10k", rb="15k", c="100n")
s.text("Pressure sensor 0 to 5 V", 88, 104)
s.text("A cable shorted to 28 V or to ground stops here.\nMON_5V measures the voltage that the sensor really gets.", 238, 40)
s.text("Inlet air: low resistance sensor (as PT100)", 114, 48, 2.5)
u = s.add("MAX31865xAP", "MAX31865AAP+", 164, 88, prefix="U", fp="Package_SO:SSOP-20_5.3x7.2mm_P0.65mm")
s.net(u, {"1": None, "2": "+3V3", "3": "TC_AVDD", "4": "RTD_BIAS", "5": "RTD_BIAS", "6": "RTD_REF", "7": "RTD_REF", "8": "RTD_F", "9": "RTD_F", "10": "RTD_P", "11": "RTD_N", "12": "RTD_N",
          "13": "GND", "14": "SPI2_MOSI", "15": "SPI2_SCK", "16": "RTD_CS", "17": "SPI2_MISO", "18": "GND", "19": "GND"}, 2)
P.open.add((u.ref, "20"))
s.v(R, "1k 0.1%", 118, 68, "RTD_BIAS", "RTD_REF", fp=R8)
s.v(C, "100n", 132, 68, "RTD_P", "RTD_N", fp=C8)
s.h("SolderJumper_2_Bridged", "Two wires", 124, 82, "RTD_F", "RTD_P", prefix="JP", fp="Jumper:SolderJumper-2_P1.3mm_Bridged_Pad1.0x1.5mm")
s.v(R, "10k", 146, 68, "RTD_F", "RTD_P", fp=R8)
s.v(C, "100n", 118, 97, "+3V3", "GND", fp=C8)
s.v(C, "100n", 130, 97, "TC_AVDD", "GND", fp=C8)
s.v(R, "10k", 142, 97, "+3V3", "RTD_CS", fp=R8)
s.text("Below 2 mA, only while measuring. Two wires: RTD_F, RTD_N.\nThree wires: cut the jumper, RTD_F and RTD_P at one end.", 114, 52)
s.text("Exhaust gas thermocouple, with cold junction and fault detection", 190, 50, 2.5)
u = s.add("MAX31856", "MAX31856MUD+", 252, 80, prefix="U", text=((6, -12.6, "left"), (6, -11, "left")))
s.net(u, {"4": "TC_PF", "3": "TC_NF", "2": "TC_NF", "5": "TC_AVDD", "8": "+3V3", "1": "GND", "14": "GND", "7": None, "13": None, "9": "TC_CS", "10": "SPI2_SCK", "11": "SPI2_MISO", "12": "SPI2_MOSI"}, 2)
P.open.add((u.ref, "6"))
s.h(R, "100R", 204, 64, "TC_P", "TC_PF", fp=R8)
s.h(R, "100R", 204, 72, "TC_N", "TC_NF", fp=R8)
s.v(C, "100n", 206, 84, "TC_PF", "TC_NF", fp=C8)
s.v(C, "10n", 194, 100, "TC_PF", "GND", fp=C8)
s.v(C, "10n", 222, 100, "TC_NF", "GND", fp=C8)
s.h("FerriteBead", "600R 1A", 284, 72, "+3V3", "TC_AVDD", fp="Inductor_SMD:L_0805_2012Metric")
s.bank(284, 86, [(C, "100n", C8), (C, "100n", C8)], "TC_AVDD", step=11)
s.v(C, "100n", 312, 86, "+3V3", "GND", fp=C8)
s.v(R, "10k", 312, 104, "+3V3", "TC_CS", fp=R8)
flag(s, 296, 100, "TC_AVDD")
s.text("Use a probe whose junction is insulated from its sheath.", 190, 55)
s.text("Clamps and ESD protection", 92, 158, 2.5)
clamp(s, 112, 174, "BAV70", "THROTTLE_S", "FUEL_P_S", "+3V3A")
clamp(s, 158, 174, "BAV70", "MON_5V", "MON_5V", "+3V3A")
esd(s, 204, 170, "RTD_F", "RTD_P")
esd(s, 76, 172, "RTD_N", "FUEL_P")
s.text("Motion sensor", 12, 118, 2.5)
u = s.add("ICM-42688-P", "ICM-42688-P", 46, 134, prefix="U")
s.net(u, {"12": "ICM_CS", "13": "ICM_SCK", "14": "ICM_MOSI", "1": "ICM_MISO", "9": "ICM_INT", "4": None, "8": "ICM_VCC", "5": "ICM_VCC", "6": "GND"}, 2)
for n in ("7", "11"):
    s.intend("GND", u, n)
for n in ("2", "3", "10"):
    P.open.add((u.ref, n))
s.h(R, "10R", 80, 128, "+3V3", "ICM_VCC", fp=R8)
s.bank(76, 142, [(C, "10n", C8), (C, "1u 25V", C8)], "ICM_VCC", step=11)
s.v(R, "10k", 106, 134, "+3V3", "ICM_CS", fp=R8)
flag(s, 116, 126, "ICM_VCC")
s.text("Air pressure", 132, 118, 2.5)
u = s.add("BMP390L", "BMP390L", 164, 134, prefix="U")
s.net(u, {"2": "I2C2_SCL", "4": "I2C2_SDA", "5": "GND", "6": "+3V3", "7": None, "10": "+3V3", "1": "+3V3", "3": "GND"}, 2)
for n in ("8", "9"):
    s.intend("GND", u, n)
s.bank(192, 136, [(C, "100n", C8), (C, "100n", C8)], "+3V3", step=11)
s.text("Memory for settings and running hours", 222, 118, 2.5)
u = s.add("CAT24C256", "24C256", 250, 136, prefix="U", fp="Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", text=((2, -7.4, "left"), (2, -5.8, "left")))
s.net(u, {"1": "GND", "2": "GND", "3": "GND", "4": "GND", "7": "GND", "8": "+3V3", "5": "EE_SDA", "6": "EE_SCL"}, 2)
s.v(R, "5.1k", 280, 134, "+3V3", "EE_SDA", fp=R8)
s.v(R, "5.1k", 292, 134, "+3V3", "EE_SCL", fp=R8)
s.v(C, "100n", 304, 134, "+3V3", "GND", fp=C8)
s.text("Spare SPI", 12, 160, 2.5)
j = s.add("Conn_01x06", "SPI2", 26, 174, prefix="J", fp="Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical", text=((-2, -7, "left"), (-2, 10, "left")))
s.net(j, {"1": "+3V3", "2": "GND", "3": "SPI2_SCK", "4": "SPI2_MOSI", "5": "SPI2_MISO", "6": "SPI2_CS"}, 3)
s.v(R, "10k", 56, 174, "+3V3", "SPI2_CS", fp=R8)

# 11 Outputs and CAN -----------------------------------------------------------------------------------------------
s = P.sheet("io", "Fuel valve, igniter, CAN, connector to the aircraft")


def switch(s, x, net, out, fuse, title):
    s.text(title, x, 12, 2.5)
    f = s.v("Fuse", "7A", x + 40, 22, "V28", fp="Fuse:Fuse_1206_3216Metric")
    # Drawn turned by 180 degrees, so that the source is on top.
    q = s.add("SI7469DP", "SI7469DP", x + 42, 38, prefix="Q", rot=180, text=((-4, -1, "right"), (-4, 1, "right")))
    s.wire((x + 40, 25), (x + 40, 34))
    v = "F_" + out
    s.join(v, (f, f.bottom), (q, "1"), (q, "2"), (q, "3"))
    r1 = s.v(R, "4.7k", x + 52, 31, fp=R8)
    s.wire((x + 40, 27), (x + 52, 27), (x + 52, 28))
    s.wire((x + 46, 38), (x + 52, 38))
    s.wire((x + 52, 34), (x + 52, 42))
    r2 = s.v(R, "10k", x + 52, 45, fp=R8)
    s.join(v, (r1, r1.top))
    s.tag(v, x + 52, 27)
    s.join(out + "_G", (q, "4"), (r1, r1.bottom), (r2, r2.top))
    s.tag(out + "_G", x + 52, 39)
    t = s.add("BC846", "BC846B", x + 50, 54, prefix="Q")
    s.wire((x + 52, 48), (x + 52, 50))
    s.join("." + out + "_C", (r2, r2.bottom), (t, "3"))
    s.tag("." + out + "_C", x + 52, 49)
    s.net(t, {"2": "GND"})
    r3 = s.h(R, "4.7k", x + 28, 54, net, fp=R8)
    r4 = s.v(R, "10k", x + 38, 59, bottom="GND", fp=R8)
    s.wire((x + 31, 54), (x + 46, 54))
    s.wire((x + 38, 54), (x + 38, 56))
    s.join(out + "_B", (r3, r3.right), (r4, r4.top), (t, "1"))
    s.tag(out + "_B", x + 32, 54)
    s.wire((x + 40, 42), (x + 40, 46), (x + 8, 46))
    d = s.v("US1D", "US1D", x + 8, 49, bottom="GND")
    s.join(out, (q, "5"), (d, d.top))
    s.tag(out, x + 12, 46, 1, 0)
    terminal(s, x + 16, 30, out, title + " M3")
    divider(s, x + 82, 28, v, fuse, rt="100k", rb="16k", c="10n")


switch(s, 12, "FUEL_VALVE", "OUT_VALVE", "FUSE_VALVE", "Fuel valve")
switch(s, 132, "IGNITION", "OUT_IGN", "FUSE_IGN", "Igniter")
s.text("On V6.1 these two were swapped (H6). The 10k at each base is new (H17): the outputs stay closed while the processor starts.", 12, 72)

s.text("CAN bus of the aircraft", 12, 84, 2.5)


def can(s, x, y, tx, rx, stb):
    u = s.add("TCAN1462V", "TCAN1462VDRQ1", x, y, prefix="U")
    s.net(u, {"1": tx, "4": rx, "8": stb, "5": "+3V3", "3": "+5V", "7": "CAN_H", "6": "CAN_L", "2": "GND"}, 2)
    s.bank(x + 24, y, [(C, "1u 25V", C8), (C, "100n", C8)], "+5V", step=11)
    s.bank(x + 50, y, [(C, "100n", C8)], "+3V3")


can(s, 38, 96, "CAN_TX", "CAN_RX", "CAN_STB")
s.v(R, "100k", 104, 96, "+3V3", "CAN_STB", fp=R8)
f = s.add("ACT45B-510-2P", "ACT45B-510-2P", 132, 96, prefix="FL")
s.net(f, {"1": "CAN_L", "4": "CANL_X", "2": "CAN_H", "3": "CANH_X"}, 2)
esd(s, 162, 96, "CANL_X", "CANH_X")
s.h(R, "62R", 186, 92, "CANL_X", "CAN_M", fp=R8)
s.h(R, "62R", 186, 100, "CANH_J", "CAN_M", fp=R8)
s.v(C, "4.7n", 206, 96, "CAN_M", "GND", fp=C8)
s.h("SolderJumper_2_Open", "Termination", 186, 108, "CANH_X", "CANH_J", prefix="JP", fp="Jumper:SolderJumper-2_P1.3mm_Open_Pad1.0x1.5mm")
s.text("Close the jumper only if the ECU sits\nat the end of the bus.", 176, 116)

s.text("Connector to the aircraft, pins 1 to 6 as on V6.1", 12, 126, 2.5)
j = s.add("Conn_01x07", "Aircraft", 26, 142, prefix="J", fp="Connector_JST:JST_XH_B7B-XH-A_1x07_P2.50mm_Vertical", text=((-2, -9, "left"), (-2, 9.5, "left")))
s.net(j, {"1": "X_SW", "2": "X_RPM", "3": "X_THR", "4": "X_12V", "5": "CANL_X", "6": "CANH_X", "7": "GND"}, 3)
s.h(R, "4.7k", 70, 134, "X_SW", "SW_IN", fp=R12)
s.v(R, "22k", 92, 134, "+3V3", "SW_IN", fp=R8)
s.v(C, "10n", 104, 134, "SW_IN", "GND", fp=C8)
s.h(R, "4.7k", 70, 144, "X_RPM", "RPM_OUT", fp=R12)
d = s.h("SS110", "SS110", 64, 154, "+12V", flip=True)
r = s.h(R, "560R 1W", 74, 154, right="X_12V", fp=R25)
s.wire((67, 154), (71, 154))
s.join(".X12_D", (d, d.right), (r, r.left))
s.tag(".X12_D", 69, 154, 0, 1)
s.text("Clamps and ESD protection", 170, 126, 2.5)
clamp(s, 190, 138, "BAT54C", "FUSE_FP", "FUSE_SP", "+3V3")
clamp(s, 232, 138, "BAT54C", "FUSE_VALVE", "FUSE_IGN", "+3V3")
clamp(s, 274, 138, "BAT54C", "SW_IN", "RPM_OUT", "+3V3")
esd(s, 190, 158, "X_SW", "X_RPM")
esd(s, 232, 158, "X_THR", "X_12V")
s.text("Every wire of this connector may touch 28 V or ground without damage.\nRPM output: 4.7k in series, for a high impedance input.", 12, 170)
divider(s, 124, 134, "X_THR", "THROTTLE_S", rt="10k", rb="2.2k", c="100n")
s.text("Throttle: 3.3 V = 18 V, as on V6.1", 118, 154)

# 12 ESP32 ---------------------------------------------------------------------------------------------------------
s = P.sheet("esp32", "ESP32-S3: web station, by CAN and serial")
u = s.add("ESP32-S3-WROOM-1", "ESP32-S3-WROOM-1-N16R2", 80, 60, prefix="U", text=((3, -24, "left"), (3, -22.4, "left")))
t = {"1": "GND", "2": "+3V3_ESP", "3": "ESP_EN", "27": "ESP_BOOT", "36": "ESP_RXM", "37": "ESP_TXM", "4": "ESP_CTX", "5": "ESP_CRX", "6": "ESP_STB", "13": "USB_N", "14": "USB_P", "25": "ESP_LED"}
for _, n, *_ in P.pins["ESP32-S3-WROOM-1"]:
    if n not in t and n not in ("40", "41"):
        t[n] = None
s.net(u, t, 2)
for n in ("40", "41"):
    s.intend("GND", u, n)
s.text("Own current limit, so a fault in the radio cannot pull the processor down", 130, 14, 2.5)
v = s.add("TPS2553", "TPS2553DBVR", 156, 28, prefix="U")
s.net(v, {"1": "+3V3", "3": "+3V3", "2": "GND", "6": "+3V3_ESP", "4": None, "5": "ESP_ILIM"}, 2)
s.v(R, "30k", 182, 34, "ESP_ILIM", "GND", fp=R8)
s.bank(196, 28, [(C, "1u 25V", C8), (C, "100n", C8)], "+3V3", step=11)
s.bank(222, 28, [(C, "22u 16V", C1206), (C, "10u 16V", C8), (C, "100n", C8)], "+3V3_ESP", step=12)
s.text("Limit about 0.85 A", 262, 28)
s.h(R, "470R", 256, 60, "ESP_RX", "ESP_RXM", fp=R8)
s.h(R, "470R", 256, 68, "ESP_TXM", "ESP_TX", fp=R8)
s.text("Start and flashing. The RT1064 can reset the module and load new firmware over the serial line.", 130, 48, 2.5)
s.v(R, "10k", 140, 64, "+3V3_ESP", "ESP_EN", fp=R8)
s.v(C, "1u 25V", 154, 64, "ESP_EN", "GND", fp=C8)
s.v(R, "10k", 168, 64, "+3V3_ESP", "ESP_BOOT", fp=R8)
d = s.v("LED", "ESP", 190, 62, "ESP_LED", flip=True, prefix="D", fp="LED_SMD:LED_1206_3216Metric")
r = s.v(R, "680R", 190, 70, bottom="GND", fp=R8)
s.wire((190, 65), (190, 67))
s.join(".ESP_LEDR", (d, d.bottom), (r, r.top))
s.tag(".ESP_LEDR", 190, 66)
s.text("Second CAN transceiver on the same bus: the module sees exactly what any other device sees", 130, 88, 2.5)
can(s, 152, 102, "ESP_CTX", "ESP_CRX", "ESP_STB")
s.v(R, "100k", 216, 102, "+3V3", "ESP_STB", fp=R8)
s.text("USB for flashing and debugging. It does not supply the board.", 130, 120, 2.5)
j = s.add("USB_C_Receptacle_USB2.0_16P", "USB-C", 150, 146, prefix="J", fp="Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12")
s.net(j, {"A1": "GND", "S1": "GND", "A4": "USB_VBUS", "A5": "USB_CC1", "B5": "USB_CC2", "A6": "USB_CP", "B6": "USB_CP", "A7": "USB_CN", "B7": "USB_CN", "A8": None, "B8": None}, 2)
for n in ("A12", "B1", "B12"):
    s.intend("GND", j, n)
for n in ("A9", "B4", "B9"):
    s.intend("USB_VBUS", j, n)
v = s.add("USBLC6-2SC6", "USBLC6-2SC6", 200, 138, prefix="U", text=((2, 6, "left"), (2, 7.8, "left")))
s.net(v, {"1": "USB_CN", "6": "USB_N", "3": "USB_CP", "4": "USB_P", "5": "USB_VBUS", "2": "GND"}, 2)
s.v(R, "5.1k", 230, 138, "USB_CC1", "GND", fp=R8)
s.v(R, "5.1k", 244, 138, "USB_CC2", "GND", fp=R8)
s.text("If the module stops, the engine control continues without it.\nN16R2: up to 85 C. N16R8 also fits, but only up to 65 C, and uses IO35 to IO37 inside: leave them open.", 12, 100)

# Root -------------------------------------------------------------------------------------------------------------
P.save(HERE, REV, DATE)
m = lambda v: "%g" % round(v * 1.27, 4)
root = P.head("Jetcu ECU, board V7: overview", REV, DATE, "A3", P.root)
root.append(["lib_symbols"])
eff = lambda z, *j: ["effects", ["font", ["size", str(z), str(z)]]] + ([["justify"] + list(j)] if j else [])
root.append(["text", Q("Jetcu ECU, board V7"), ["at", m(14), m(18), "0"], eff(5, "left", "bottom"), ["uuid", uid("root", "title")]])
root.append(["text", Q("Generated by hardware/v7/kicad/generate.py. Sheets are connected by the names of their global labels."), ["at", m(14), m(24), "0"], eff(2, "left", "bottom"), ["uuid", uid("root", "sub")]])
order = [["starter", "converter", "battery"], ["pump", "separator", "io"], ["trip", "supply", "analog"], ["mcu_io", "mcu_power", "esp32"]]
byname = {s.name: s for s in P.sheets}
assert sorted(sum(order, [])) == sorted(byname)
for r, row in enumerate(order):
    for c, n in enumerate(row):
        x, y, s = 14 + 102 * c, 34 + 42 * r, byname[n]
        root.append(["sheet", ["at", m(x), m(y)], ["size", m(92), m(30)], ["stroke", ["width", "0.3"], ["type", "solid"]], ["fill", ["color", "245", "245", "235", "1"]], ["uuid", uid(n, "sheet")],
                     ["property", Q("Sheetname"), Q(n), ["at", m(x), m(y - 0.6), "0"], eff(2.2, "left", "bottom")],
                     ["property", Q("Sheetfile"), Q(n + ".kicad_sch"), ["at", m(x), m(y + 30.6), "0"], eff(1.2, "left", "top")],
                     ["instances", ["project", Q(P.name), ["path", Q("/" + P.root), ["page", Q(str(s.n + 1))]]]]])
        root.append(["text", Q("\\n".join(wrap for wrap in __import__("textwrap").wrap(s.title, 46))), ["at", m(x + 3), m(y + 14), "0"], eff(2, "left", "bottom"), ["uuid", uid("root", n)]])
root.append(["sheet_instances", ["path", Q("/"), ["page", Q("1")]]])
with open(os.path.join(HERE, "jetcu_v7.kicad_sch"), "w") as f:
    f.write(dump(root) + "\n")
with open(os.path.join(HERE, "jetcu_v7.kicad_pro"), "w") as f:
    json.dump({"meta": {"filename": "jetcu_v7.kicad_pro", "version": 1}}, f, indent=2)
    f.write("\n")
with open(os.path.join(HERE, "sym-lib-table"), "w") as f:
    f.write('(sym_lib_table\n  (lib (name "jetcu")(type "KiCad")(uri "${KIPRJMOD}/jetcu.kicad_sym")(options "")(descr "Symbols of board V7"))\n)\n')

# Every pin of every part must be connected or left open on purpose.
bad = 0
for s in P.sheets:
    for p in s.parts:
        for un, n, name, *_ in P.pins[p.sym]:
            if p.ref[0] != "#" and un in (0, p.unit) and (p.ref, n) not in P.intent and (p.ref, n) not in P.open:
                print("not connected:", s.name, p.ref, p.value, n, name)
                bad += 1
with open(os.path.join(HERE, "intended_nets.csv"), "w", newline="") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow(["part", "pin", "net"])
    key = lambda k: (k[0], k[1])
    for k in sorted(P.intent, key=key):
        w.writerow([k[0], k[1], P.intent[k]])
# What to buy. Where only a requirement stands here, every part that meets it is fine.
GENERIC = {"R_": "1 %, 100 ppm/K, 0805 with 150 V", "C_": "X7R, 50 V if no voltage is given"}
ORDER = {
    "IPF067N20NM6": "IPF067N20NM6ATMA1, D2PAK with 7 pins. Not the IPB or IPT type", "SI7469DP": "SI7469DP-T1-GE3", "TPH1R306PL": "TPH1R306PL,L1Q: compare the package outline with the footprint",
    "TMCS1123B1AQDVGR": "25 mV/A version B1A. The other versions trip at another current. Footprint from the datasheet, DVG0010A", "FD6288Q": "Fortior FD6288Q, QFN-24", "INA241A2": "INA241A2IDR", "LMV339": "LMV339IDR", "LM5060": "LM5060MMX/NOPB", "TPS3823-33": "TPS3823-33QDBVRQ1, 125 C",
    "ESP32-S3-WROOM-1-N16R2": "85 C. ESP32-S3-WROOM-1-N16R8 only if the air at the module stays below 65 C", "AP2112K-3.3": "AP2112K-3.3TRG1",
    "24C256": "Type for 125 C, 3.3 V", "ADC128S102CIMT": "ADC128S102CIMT/NOPB, TSSOP-16, 105 C", "BC846B": "65 V", "MBR0540": "40 V, 0.5 A, SOD-123", "US1D": "200 V, 1 A, fast. Not US1A or US1B", "SS110": "100 V, 1 A",
    "SMDJ30A": "Unidirectional, 3 kW. Not SMDJ33A", "SMDJ120A": "Unidirectional, 3 kW",
    "1m 3W": "Metal element, 1 %, 3 W or more, low inductance, for example Bourns CSS2H-2512R-1L00F", "2m 3W": "Metal element, 1 %, 3 W or more, low inductance",
    "47R 3W": "Pulse proof, 1 J in 0.5 s", "2.2R 1W": "Pulse proof, 13 A peak for some microseconds", "4.7R 1W": "Not fitted at first", "4.7R 3W": "Thick film, pulse proof, low inductance, not wire wound",
    "2.2n 250V C0G": "C0G, 250 V or more", "4.7n 100V C0G": "C0G",
    "2.2u 250V": "X7T or X7R. At 100 V at least 1.2 uF must remain", "10u 50V": "X7R. At 28 V at least 4 uF must remain", "4.7u 100V": "X7R",
    "470u 50V": "Low ESR, 105 C, 5000 h or more, ripple current 2 A or more", "220u 160V": "105 C, 5000 h or more", "100u 63V": "Low ESR, 105 C",
    "7A": "6125, 63 V or more, breaking capacity 100 A or more", "0.1A 60V": "Resettable fuse, 1812, 0.1 A hold, 60 V", "600R 1A": "600 Ohm at 100 MHz, 1 A",
    "1k 0.1%": "0.1 %, 25 ppm/K or better: it is the reference of the inlet temperature", "MAX31865AAP+": "SSOP-20, -40 to 125 C",
    "4.7p": "C0G", "10p": "C0G", "100p": "C0G", "100p C0G": "C0G", "4.7u VLCF5028T-4R7N1R5-2": "Footprint of V6.1, the one named here is a placeholder",
    "UCC21540DW": "UCC21540DWR, the 8 V version. Not UCC21540A", "TPS2553DBVR": "Not TPS2553DBVR-1, which stays off after an overload", "1n C0G": "C0G", "10n C0G": "C0G", "10k NTC": "10 k at 25 C, B 3435 or as in the firmware table, 125 C",
}
group = {}
for s in P.sheets:
    for p in s.parts:
        if p.ref[0] != "#" and p.unit == 1:
            group.setdefault((p.value, p.fp.split(":")[-1], "not fitted" if p.fields.get("dnp") else ""), set()).add(p.ref)
with open(os.path.join(HERE, "..", "bom.csv"), "w", newline="") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow(["quantity", "value", "footprint", "note", "order", "parts"])
    for k in sorted(group, key=lambda k: (min(r.rstrip("0123456789") for r in group[k]), k)):
        v, fp, note = k
        w.writerow([len(group[k]), v, fp, note, ORDER.get(v, "") or GENERIC.get(fp[:2], ""), " ".join(sorted(group[k]))])
print("%d sheets, %d parts, %d pins, %d nets" % (len(P.sheets), len({p.ref for s in P.sheets for p in s.parts if p.ref[0] != "#"}), len(P.intent), len(set(P.intent.values()))))
if bad:
    raise SystemExit(1)
