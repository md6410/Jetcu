#!/usr/bin/env python3
"""The complete program for board V7 on a simulated processor, see board.cs.

test_board.py <renode> <jetcu_v7.elf> [name of a test ...]"""
import struct
import sim
from bench import *


def test_start():
    e = Ecu()
    e.run(0.03)
    s = e.state()
    check("everything off at first", s["MAIN_SW_EN"] + s["GATE_12V_EN"] + s["FUEL_VALVE"] + s["IGNITION"] + s["converter"] + s["bridges"] == "00000000", s)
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
    near("generator bus", v.get("v_generator"), 24.3, 0.3)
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
        e.low("TRIP_FP", True)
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
    check("no start without a reason to refuse", not any("refused" in t for t in e.texts), e.texts)
    e.quiet("speed")
    e.close()


def volts(e, what):
    return float(e.state()[what])


def turn(e, now, rpm):
    while now != rpm:
        now = min(now * 1.2 + 2000, rpm) if now < rpm else max(now * 0.7 - 1000, rpm)
        e.set("rpm", now)
        e.wait(0.05)


def test_generator():
    """The engine runs: the generator charges the battery, then the battery is lost, then the voltage is too high"""
    e = Ecu()
    e.control = 0.5
    e.set("throttle", 5.0)
    e.set("egt", 500.0)
    e.run(0.9)
    e.connect()
    e.parameters()
    e.change("engine.has_generator", 1.0)
    e.change("engine.confirmed", 1.0)
    turn(e, 0, 101000)
    # A complete start takes too long here. The program is told that the start is over
    e.poke(e.symbol["app"] + offset("ecu_app.h", "ecu_app", "engine.mode"), offset("ecu_app.h", "JC_RUN", None), "Byte")
    e.wait(0.3)
    e.set("peaks", 0)
    e.set("load", 5)
    e.wait(0.2)
    s = e.state()
    check("the engine runs", s["FUEL_VALVE"] == "1", (s, e.texts))
    check("the converter works", s["converter"] == "1", (s, e.texts))
    near("current into battery and load", e.signals.get("i_converter"), 25.0, 1.0)
    near("generator", e.signals.get("v_generator"), float(s["VBUS"]), 1.0)
    check("no reverse current", float(s["MINCOIL"]) > -3, s)
    check("nothing breaks", float(s["MAXV28"]) < 26 and float(s["MAXCOIL"]) < 25, s)
    e.set("peaks", 0)
    e.wait(0.1)
    s = e.state()
    lost, alone = float(s["LOST"]), float(s["ALONE"])
    check("the MOSFETs help the diodes", lost < 0.45 * alone and float(s["FET"]) > 0.6 and float(s["BACK"]) < 1, s)
    print("  bridge of the starter: %.1f W, %.1f W with diodes only" % (lost / 0.1, alone / 0.1))
    near("the engine speed is still right", e.signals.get("rpm"), 101000, 500)
    e.low("TRIP_ST", True)
    e.wait(0.02)
    e.set("peaks", 0)
    e.wait(0.02)
    check("a trip: diodes only", float(e.state()["FET"]) == 0 and e.state()["converter"] == "1", e.state())
    e.low("TRIP_ST", False)
    e.wait(0.2)
    e.set("peaks", 0)
    e.wait(0.02)
    check("the MOSFETs come back", float(e.state()["FET"]) > 0.6, e.state())
    e.quiet("charging")
    for pin in ("TRIP_OV", "TRIP_BK"):       # without the program: 1 ms later at the latest
        e.low(pin, True)
        e.run(0.001)
        check(pin + " switches the converter off", e.state()["converter"] == "0", e.state())
        e.low(pin, False)
        e.wait(0.05)
        check(pin + ": it goes on", e.state()["converter"] == "1", e.state())
    e.set("peaks", 0)

    e.set("battery_lost", 1)
    e.wait(0.1)
    s = e.state()
    near("28 V without the battery", float(s["V28"]), 28.0, 0.4)
    check("no jump of the 28 V side", float(s["MAXV28"]) < 30.5, s)
    check("nor of the generator", float(s["MAXVBUS"]) < 66.5 and float(s["MINCOIL"]) > -4, s)
    e.set("load", 20)
    e.wait(0.1)
    near("with more load", volts(e, "V28"), 28.0, 0.4)
    check("no text", not e.texts, e.texts)
    e.quiet("battery lost")

    e.set("battery_lost", 0)
    e.wait(0.05)
    check("the battery comes back", e.state()["converter"] == "1", e.state())
    e.set("peaks", 0)
    e.set("volts_per_krpm", 1.1)
    e.wait(0.1)
    s = e.state()
    check("the generator is shorted", s["short"] == "1" and s["converter"] == "0", s)
    check("before anything breaks", float(s["MAXVBUS"]) < 116, s)
    check("the station hears of it", any("generator is shorted" in t for t in e.texts), e.texts)
    e.wait(0.4)
    check("the engine stops", e.state()["FUEL_VALVE"] == "0", e.state())
    turn(e, 101000, 0)
    for _ in range(10):          # not before the 100 V side has come down: only the dividers discharge it
        e.wait(0.6)
        if e.state()["short"] == "0":
            break
    check("the short ends with the engine", e.state()["short"] == "0", e.state())
    e.quiet("short")
    e.close()


def test_crank():
    """Cold cranking: battery, converter, starter"""
    e = Ecu()
    e.control = 0.0
    e.run(0.9)
    e.connect()
    e.parameters()
    e.change("engine.confirmed", 1.0)
    good = e.params["starter.pwm_khz"][1]
    e.change("starter.pwm_khz", 30.0)
    e.wait(0.1)
    e.ask(0x86, struct.pack("<Bf", 2, 0.0), 0.1)
    check("a frequency at which all measure at once is refused", any("settings contain an error" in t for t in e.texts), e.texts)
    e.change("starter.pwm_khz", good)
    e.wait(0.1)
    seen = len(e.texts)
    e.change("power.out_i_max", 38.0)            # the core of the library would take it, this board does not
    e.wait(0.1)
    e.ask(0x86, struct.pack("<Bf", 2, 0.0), 0.1)
    check("more than 36 A are refused", any("settings contain an error" in t for t in e.texts[seen:]), e.texts)
    e.change("power.out_i_max", 36.0)            # with this the crank below has to work
    e.wait(0.1)
    e.set("peaks", 0)
    e.ask(0x86, struct.pack("<Bf", 4, 0.0), 0.06)
    e.wait(1.4)
    s = e.state()
    check("the starter turns", float(s["starter"]) > 8000, s)
    near("engine speed", e.signals.get("rpm"), float(s["starter"]), 0.1 * float(s["starter"]))
    near("the station sees what flows back", e.signals.get("i_converter"), -3.0, 5.0)
    volts = []                                  # the starter pulls 1.5 V up and down: the mean counts
    for _ in range(12):
        e.run(0.00037)
        volts.append(float(e.state()["VBUS"]))
    check("the converter connects the battery", s["converter"] == "1" and sum(volts) / 12 > float(s["V28"]) - 0.4, volts)
    check("nothing else", s["FUEL_VALVE"] + s["IGNITION"] == "00")
    e.quiet("crank")
    e.low("TRIP_12V", True)
    e.run(0.001)
    s = e.state()
    check("without gate supply all is off", s["bridges"] + s["converter"] == "0000", s)
    e.low("TRIP_12V", False)
    e.low("TRIP_ST", True)
    e.wait(0.05)
    check("a trip stops the starter", e.state()["bridges"] == "000", e.state())
    e.low("TRIP_ST", False)
    e.ask(0x86, struct.pack("<Bf", 1, 0.0), 0.1)
    s = e.state()
    check("then the converter is off", s["converter"] == "0" and float(s["IBK"]) == 0, s)
    e.quiet("end")
    e.close()


IGNITER, PUMP, CONVERTER, PASS, GATES = 1, 3, 5, 6, 7


def bench():
    """A new board on the bench: no engine, no sensor at the exhaust, no starter"""
    e = Ecu()
    e.control = 0.0
    e.set("open_tc", 1)
    e.run(0.9)
    e.connect()
    return e, lambda what, value=0.0: (e.acks.clear(), e.action(6, what, value), e.acks[-1][1] if e.acks else None)[2]


def test_bench_gates():
    e, test = bench()
    e.wait(1.2)                                  # the 12 V came less than a second ago
    check("no trip at first", e.signals.get("io_trip") == 0, e.signals.get("io_trip"))

    for k, pin in enumerate(("TRIP_ST", "TRIP_FP", "TRIP_SP", "TRIP_BK", "TRIP_REV", "TRIP_12V", "TRIP_OV")):
        e.low(pin, True)
        e.run(0.02)
        e.low(pin, False)
        e.wait(0.06)
        check("the station shows " + pin, int(e.signals["io_trip"]) >> k == 1, e.signals["io_trip"])
    e.wait(1.15)
    check("and that it is over", e.signals.get("io_trip") == 0, e.signals.get("io_trip"))
    e.quiet("trips")

    check("no fuel pump without a temperature", test(PUMP, 0.3) == 1 and "temperature" in e.acks[-1][2], e.acks)
    check("nor sparks", test(IGNITER) == 1 and e.state()["IGNITION"] == "0", e.acks)
    for m, name in enumerate(("starter", "pump", "separator")):
        check("gates of the " + name, test(GATES + m) == 0, e.acks)
        e.wait(0.1)
        s = e.state()
        legs = ["0.00/0.00/0.00"] * 3
        legs[m] = "0.50/0.50/0.50"
        check("half high, half low: " + name, s["HIGH"] == ",".join(legs) and s["converter"] == "0", s)
        check("nothing turns", abs(float(s[name])) < 30, s)
    e.low("TRIP_SP", True)
    e.run(0.001)
    check("a trip ends it", e.state()["bridges"] == "000", e.state())
    e.low("TRIP_SP", False)
    e.wait(0.4)
    check("and it stays off", e.state()["bridges"] == "000", e.state())
    check("the station says why", any("separator off: hardware trip" in t for t in e.texts), e.texts)
    test(0)
    check("on again", test(GATES + 2) == 0, e.acks)
    e.wait(0.1)
    check("gates again", e.state()["bridges"] == "001", e.state())
    test(0)
    e.quiet("gates")
    e.close()


def test_bench_pass():
    e, test = bench()
    check("battery to the 100 V side", test(PASS) == 0, e.acks)
    e.set("peaks", 0)
    e.wait(0.3)
    s = e.state()
    check("the two sides are connected", s["converter"] == "1" and abs(float(s["VBUS"]) - float(s["V28"])) < 1.0, s)      # coils and capacitors still swing by 0.7 V
    check("without the starter", s["bridges"] == "000", s)
    check("and with little current", float(s["MAXCOIL"]) < 25 and float(s["MINCOIL"]) > -25, s)
    test(0)
    e.wait(0.1)
    check("off again", e.state()["converter"] == "0", e.state())
    e.quiet("pass")
    e.close()


def test_bench_converter():
    e, test = bench()
    e.parameters()
    check("the converter waits for a voltage", test(CONVERTER) == 0, e.acks)
    e.wait(0.2)
    check("off without it", e.state()["converter"] == "0", e.state())
    e.change("power.out_i_max", 2.0)
    e.set("lab_amps", 2.0)
    e.set("lab_volts", 60.0)
    e.wait(0.2)
    e.set("peaks", 0)
    e.wait(0.2)
    s = e.state()
    check("it works with a laboratory supply", s["converter"] == "1", (s, e.texts))
    near("2 A into the battery", e.signals.get("i_converter"), 2.0, 0.3)
    near("the supply is not overloaded", float(s["VBUS"]), 60.0, 1.0)
    check("no current back", float(s["MINCOIL"]) > -3, s)
    e.change("power.out_i_max", 25.0)            # more than the supply can give: the input must not collapse
    e.wait(0.3)
    s = e.state()
    check("a weak supply is not pulled down", float(s["VBUS"]) > 38 and s["converter"] == "1", s)
    e.set("lab_amps", 20.0)
    e.wait(0.3)
    near("full current", e.signals.get("i_converter"), 25.0, 1.0)
    for n in range(2):
        e.set("peaks", 0)
        e.set("load", 8 * n)
        e.set("battery_lost", 1)
        e.wait(0.05)
        s = e.state()
        check("battery lost: no jump", float(s["MAXV28"]) < 30.5 and float(s["MAXVBUS"]) < 61, s)
        e.set("battery_lost", 0)
        e.wait(0.05)
    check("no text", not any("converter" in t for t in e.texts), e.texts)
    e.control = None                             # the page is closed
    e.wait(1.5)
    check("off without the station", e.state()["converter"] == "0", e.state())
    e.quiet("converter")
    e.close()


def test_can():
    can()


def test_crash_hang():
    crash("hang", "the program hung")


def test_crash_motor():
    crash("motor", "motor control stood still")


def test_crash_fault():
    crash("fault", "error in the program")


def test_watchdog():
    watchdog()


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


def test_update():
    e = Ecu()
    e.run(0.9)
    e.connect()
    e.ask(0x89, b"\x07")
    check("the version", e.program[:3] == (0, 1, 0) and len(e.about[0]) > 5 and e.about[1:] == ["", ""], (e.program, e.about))
    e.ask(0x8B, struct.pack("<BI", 1, 4))
    e.ask(0x8B, struct.pack("<BI", 2, 0) + b"abcd")
    check("a wrong file is refused", e.program[0] == 0 and "not a program" in e.about[2], (e.program, e.about))
    e.ask(0x8B, b"\x03")
    check("nothing to install", e.program[0] == 0 and "not complete" in e.about[2], (e.program, e.about))
    old = e.about[0]
    upload(e, image("test 2"))
    e.ask(0x8B, b"\x03")
    check("being installed", e.program[0] == 3, (e.program, e.about))
    back(e, 6)
    check("the new program runs, on trial", e.about[:2] == ["test 2", old] and e.program[1] == 7, (e.program, e.about))
    s = e.state()
    check("the whole flash work", int(s["erased"]) >= 10 and int(s["programmed"]) >= 3 * 580, s)
    e.quiet("update")
    e.ask(0x86, struct.pack("<Bf", 2, 0), 0.05)
    check("no start on trial", any("on trial" in t for t in e.texts), e.texts)
    later(e, 9.3)
    e.wait(0.1)
    e.ask(0x89, b"\x07")
    check("not kept before its 10 s", e.program[1] == 7, (e.program, e.about))
    for _ in range(6):                           # how far it is depends on how fast it started
        e.wait(0.2)
        e.ask(0x89, b"\x07")
        if e.program[2]:
            break
    check("kept", e.program[:3] == (0, 5, 1), (e.program, e.about))
    check("the main loop goes on", not any("restarted" in t for t in e.texts), e.texts)
    e.quiet("after the update")
    e.close()


def test_update_back():
    e = Ecu()
    e.load(image("older"), OLD)
    e.run(0.9)
    e.connect()
    e.ask(0x89, b"\x07")
    old = e.about[0]
    check("there is one before", e.program[1] == 5 and e.about[1] == "older", (e.program, e.about))
    e.ask(0x8B, b"\x05")
    back(e, 6)
    check("the older program runs, on trial", e.about[:2] == ["older", old] and e.program[1] == 7, (e.program, e.about))
    e.quiet("back")
    e.close()


def test_update_hang():
    def hang(data):
        data[0x100:0x102] = b"\xFE\xE7"          # b .
        data[0x404:0x408] = struct.pack("<I", RUN + 0x101)
    e = Ecu()
    e.load(b"\0" * 64, OLD)
    waiting(e, image("hangs", hang))
    e.run(2.5)
    check("the new program is in its place", "7265" not in e.command(f"sysbus ReadDoubleWord {RUN + 32}") and
          int(e.command(f"sysbus ReadDoubleWord {RUN + 32}").strip(), 16) == struct.unpack("<I", b"hang")[0])
    e.run(25)
    text = e.problems()
    check("the watchdog ends it", text == "watchdog", text)
    back(e, 6)
    check("the program before is back", e.program[:3] == (0, 1, 2) and e.about[0] not in ("hangs", ""), (e.program, e.about))
    e.quiet("hang")
    e.close()


def test_update_silent():
    e = Ecu()
    waiting(e, image("no line"))                 # it runs, but nobody hears from it
    e.run(2.2)
    for n in range(3):
        e.run(0.6)
        check("it runs", e.state()[e.gate] in "01", e.state())
        later(e, 59.9)
        e.run(0.2)
    back(e, 6)
    check("the program before is back", e.program[:3] == (0, 1, 2) and e.about[0] not in ("no line", ""), (e.program, e.about))
    e.quiet("silent")
    e.close()


if __name__ == "__main__":
    main(globals())
