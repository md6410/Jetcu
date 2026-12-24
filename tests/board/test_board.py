#!/usr/bin/env python3
"""The complete program for board V7 on a simulated processor, see v7.cs.

test_board.py <renode> <jetcu_v7.elf> [name of a test ...]"""
import struct, subprocess, sys
import sim

checks = failures = 0


def check(what, good, more=""):
    global checks, failures
    checks += 1
    if not good:
        failures += 1
        print(f"FAILED: {what} {more}", flush=True)


def near(what, value, expected, tolerance):
    check(what, value is not None and abs(value - expected) <= tolerance, f"is {value}, expected {expected}")


class Ecu(sim.Board):
    """The board with a web station at the serial line"""
    def __init__(self):
        super().__init__(renode, elf)
        self.raw, self.texts, self.signals, self.names, self.params, self.acks, self.faults = b"", [], {}, {}, {}, [], 0
        self.monitored, self.hello = [], None
        self.control = None
        out = subprocess.run(["arm-none-eabi-nm", elf], capture_output=True, text=True).stdout
        self.symbol = {x.split()[-1]: int(x.split()[0], 16) for x in out.splitlines() if len(x.split()) == 3}

    def listen(self):
        got, self.raw = sim.frames(self.raw + self.received())
        for kind, d in got:
            if kind == 1:
                self.hello = d
            elif kind == 2:
                index, _, _, value = struct.unpack("<HBBf", d[:8])
                self.params[d[20:].split(b"\0")[0].decode()] = (index, value)
            elif kind == 4:
                self.names[struct.unpack("<H", d[:2])[0]] = d[3:].split(b"\0")[0].decode().lower()
            elif kind == 5:
                self.faults = struct.unpack("<Q", d[4:12])[0]
                for i in range((len(d) - 12) // 4):
                    self.signals[self.names.get(i, i)] = struct.unpack("<f", d[12 + 4 * i:16 + 4 * i])[0]
            elif kind == 6:
                self.texts.append(d[1:].split(b"\0")[0].decode())
            elif kind == 10:
                self.acks.append((d[0], d[1], d[2:].split(b"\0")[0].decode()))

    def wait(self, seconds):
        """Lets time pass. The station sends its CONTROL message as in the browser"""
        while seconds > 0.0001:
            if self.control is not None:
                self.send(sim.frame(0x86, struct.pack("<Bf", 0, self.control)))
            step = min(seconds, 0.2)
            self.run(round(step, 4))
            seconds -= step
        self.listen()

    def ask(self, kind, data=b"", seconds=0.03):
        self.send(sim.frame(kind, data))
        self.wait(seconds)

    def connect(self):
        self.ask(0x81)
        self.ask(0x84, seconds=0.25)

    def parameters(self):
        for start in range(0, 280, 40):
            self.ask(0x82, struct.pack("<HH", start, 40), 0.15)

    def change(self, name, value):
        self.ask(0x83, struct.pack("<Hf", self.params[name][0], value))

    def action(self, what, value=0.0, extra=0.0):
        self.ask(0x88, struct.pack("<Bff", what, value, extra))

    def poke(self, address, value):
        self.command(f"sysbus WriteDoubleWord 0x{address:X} 0x{value:X}")

    def quiet(self, what):
        text = self.problems()
        check(what + ": the simulated hardware complains", text == "none", text)


def test_start():
    e = Ecu()
    e.run(0.03)
    s = e.state()
    check("everything off at first", s["MAIN_SW_EN"] + s["GATE_12V_EN"] + s["FUEL_VALVE"] + s["IGNITION"] + s["BK_H1"] + s["BK_L2"] == "000000", s)
    check("the capacitors charge through the resistors", s["PRECHARGE"] == "1")
    e.connect()
    check("name", e.hello and e.hello.endswith(b"Jetcu V7\0"), e.hello)
    e.wait(1.2)
    s = e.state()
    check("power is on", s["PRECHARGE"] + s["MAIN_SW_EN"] + s["GATE_12V_EN"] == "011", s)
    e.set("throttle", 7.0)
    e.wait(0.6)
    v = e.signals
    near("battery", v.get("v_battery"), 25.0, 0.1)
    near("generator bus", v.get("v_generator"), 24.2, 0.1)
    near("current", v.get("i_supply"), 2.5, 0.05)
    near("exhaust", v.get("egt"), 21.0, 0.1)
    near("inlet", v.get("t_inlet"), 20.0, 0.1)
    near("starter temperature", v.get("t_starter"), 25.0, 0.2)
    near("board temperature", v.get("t_board"), 25.0, 0.1)
    near("air pressure", v.get("p_ambient"), 98.3, 0.05)
    near("knob", v.get("v_control"), 7.0, 0.05)
    near("engine stands", v.get("rpm"), 0.0, 1.0)
    check("no text about missing chips", not e.texts, e.texts)

    e.parameters()
    check("all settings", len(e.params) == struct.unpack("<H", e.hello[1:3])[0], len(e.params))
    e.change("engine.idle_rpm", 43210.0)
    e.ask(0x87)
    check("saved", any(a[1] == 0 for a in e.acks), e.acks)
    e.wait(1.0)
    pages = int(e.state()["pages"])
    check("pages written", 30 < pages < 100, pages)
    e.quiet("first run")

    e.command("machine Reset")
    e.params, e.raw = {}, b""
    e.run(0.1)
    e.connect()
    e.parameters()
    near("a setting survives", e.params.get("engine.idle_rpm", (0, None))[1], 43210.0, 0.01)
    e.wait(0.5)
    check("no text after an ordinary restart", not e.texts, e.texts)
    e.quiet("second run")
    e.close()


def pump(esc):
    e = Ecu()
    e.control = 0.0
    e.set("esc_pump", int(esc))
    e.run(0.9)
    e.connect()
    e.parameters()
    if esc:
        e.change("pump.mode", 1.0)
        e.change("pump.rpm_max", 15000.0)
        e.change("pump.full_rpm", 15000.0)
    e.wait(0.2)
    e.action(6, 3.0, 0.4)
    e.wait(1.6)
    want = 6000.0 if esc else 10000.0
    near("the pump turns", float(e.state()["pump"]), want, 0.03 * want)
    near("and the station sees it", e.signals.get("rpm_pump"), want, 0.03 * want)
    check("only the pump", e.state()["starter"] + e.state()["separator"] == "00")
    check("valve closed", e.state()["FUEL_VALVE"] == "0")
    e.quiet("pump")
    if not esc:
        e.set("trip_pump", 1)
        e.wait(0.2)
        check("a trip stops the pump", float(e.state()["pump"]) < 9000 and e.state()["bridges"] == "000", e.state())
        e.quiet("trip")
    else:                                       # the page is closed: nothing may go on turning
        e.control = None
        e.wait(2.0)
        check("the pump stops without the station", e.state()["bridges"] == "000", e.state())
    e.close()


def test_pump_foc():
    pump(False)


def test_pump_esc():
    pump(True)


def test_speed():
    e = Ecu()
    e.control = 0.0
    e.run(0.9)
    e.connect()
    now = 0
    for rpm in (6000, 60000, 120000):
        while now < rpm:                         # a rotor does not jump, and the ECU knows that
            now = min(now * 1.2 + 2000, rpm)
            e.set("rpm", now)
            e.wait(0.05)
        e.wait(0.3)
        near("engine speed from the starter", e.signals.get("rpm"), rpm, max(0.005 * rpm, 150))
    before = int(e.state()["edges"])
    e.wait(0.1)
    near("pulses for the aircraft", (int(e.state()["edges"]) - before) / 2 / 0.1, 2000, 60)
    while now > 0:
        now = max(now * 0.7 - 1000, 0)
        e.set("rpm", now)
        e.wait(0.05)
    e.wait(0.3)
    near("engine stands", e.signals.get("rpm"), 0.0, 100.0)
    e.ask(0x86, struct.pack("<Bf", 2, 0.0), 0.1)
    check("no engine start without the converter", any("converter" in t for t in e.texts), e.texts)
    check("nothing moves", e.state()["bridges"] == "000" and e.state()["FUEL_VALVE"] == "0")
    e.quiet("speed")
    e.close()


def test_can():
    e = Ecu()
    e.run(0.6)
    sent = e.command("gpio1 CanSent").split()
    check("messages on the bus", len(sent) > 10, sent[:5])
    check("speed of the bus", e.command("gpio1 CanSpeed").startswith("500.0"), e.command("gpio1 CanSpeed"))
    # The station over CAN: its bytes in frames of 8
    hello = sim.frame(0x81)
    e.command(f"gpio1 CanIn \"1FFFFFF1x#{hello.hex()}\"")
    e.run(0.3)
    answer = b"".join(bytes.fromhex(x.split("#")[1]) for x in e.command("gpio1 CanSent").split() if x.startswith("1FFFFFF0x"))
    check("the station works over CAN", any(k == 1 for k, _ in sim.frames(answer)[0]), answer[:40])
    e.set("alone", 1)
    e.run(1.5)
    e.command("gpio1 CanSent")
    e.set("alone", 0)
    e.run(0.7)
    check("it goes on after nobody was there", len(e.command("gpio1 CanSent").split()) > 5)
    e.quiet("CAN")
    e.close()


def test_crash():
    e = Ecu()
    e.control = 0.0
    e.run(0.9)
    e.connect()
    e.parameters()
    e.wait(0.2)
    e.action(6, 3.0, 0.4)
    e.wait(0.8)
    check("the pump turns", float(e.state()["pump"]) > 5000, e.state()["pump"])

    program = 0x703F0000                         # not used by the firmware
    for name, text in (("hang", "the program hung"), ("motor", "motor control stood still"), ("fault", "error in the program")):
        e.texts = []
        if name != "hang":
            e.wait(0.2)
            e.action(6, 3.0, 0.4)
            e.wait(0.5)
        check("the bridge of the pump works", e.state()["bridges"] == "010", e.state())
        if name == "hang":
            e.poke(program, 0xE7FEE7FE)          # b . with the interrupts on
            e.command(f"cpu PC {program}")
            e.run(0.12)
        elif name == "motor":                    # the interrupt of the motors does not come any more
            e.poke(0xE000E18C, 1 << 118 - 96)
            e.run(0.006)
        else:                                    # an instruction that does not exist
            e.poke(program, 0xDE00DE00)
            e.command(f"cpu PC {program}")
            e.run(0.001)
        s = e.state()
        check(name + ": bridges and valve off", s["bridges"] + s["FUEL_VALVE"] + s["IGNITION"] == "00000", s)
        e.run(0.05)
        e.received()
        e.raw = b""
        e.run(0.9)
        e.connect()
        e.wait(0.3)
        check("restart after: " + name, any(text in t for t in e.texts), e.texts)
        check("it works again", e.state()["MAIN_SW_EN"] == "1")
    e.close()


def test_watchdog():
    e = Ecu()
    e.run(0.9)
    flash = 0x70000000 + 0x3F0000
    e.poke(flash, 0xE7FEB672)                    # cpsid i; b .
    e.command(f"cpu PC {flash}")
    e.run(0.7)
    text = e.problems()
    check("the watchdog notices", "watchdog" in text, text)
    e.run(0.8)
    e.connect()
    e.wait(0.2)
    check("and the station hears of it", any("watchdog" in t for t in e.texts), e.texts)
    e.close()


def test_power():
    e = Ecu()
    e.set("short", 1)
    e.set("no_eeprom", 1)
    e.set("open_tc", 1)
    e.connect()
    e.wait(3.5)
    s = e.state()
    check("the switch stays open with a short circuit", s["MAIN_SW_EN"] + s["PRECHARGE"] + s["GATE_12V_EN"] == "000", s)
    check("text about it", any("short circuit" in t for t in e.texts), e.texts)
    check("text about the memory", any("memory" in t for t in e.texts), e.texts)
    e.set("short", 0)
    e.wait(1.0)
    check("a pause before the next try", e.state()["PRECHARGE"] == "0")
    e.quiet("power")
    e.close()


if __name__ == "__main__":
    renode, elf = sys.argv[1:3]
    tests = {k[5:]: f for k, f in globals().items() if k.startswith("test_")}
    for name in sys.argv[3:] or tests:
        tests[name]()
    print(f"board {' '.join(sys.argv[3:]) or 'all'}: {checks} checks, {failures} failures")
    sys.exit(failures != 0)
