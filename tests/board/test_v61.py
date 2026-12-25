#!/usr/bin/env python3
"""The complete program for board V6.1 on a simulated processor, see board.cs.

test_v61.py <renode> <jetcu_v61.elf> [name of a test ...]"""
import struct
import sim
from bench import *


def ready(values=()):
    """The page is open and the 10 V are on"""
    e = Ecu()
    e.control = 0.0
    e.run(0.9)
    e.connect()
    e.parameters()
    for name, value in values:
        e.change(name, value)
    e.wait(0.3)
    return e


def test_start():
    e = Ecu()
    e.run(0.03)
    s = e.state()
    check("everything off at first", s["GATE_10V_EN"] + s["FUEL_VALVE"] + s["IGNITION"] + s["converter"] + s["bridges"] == "0000000", s)
    e.connect()
    check("name", e.hello and e.hello.endswith(b"Jetcu V6.1\0"), e.hello)
    e.wait(0.8)
    s = e.state()
    check("the 10 V are on", s["GATE_10V_EN"] + s["bridges"] + s["converter"] == "10000", s)
    e.set("throttle", 7.0)
    e.wait(0.6)
    v = e.signals
    near("battery", v.get("v_battery"), 25.0, 0.1)
    near("generator bus", v.get("v_generator"), 24.3, 0.3)
    near("current", v.get("i_supply"), 2.5, 0.05)
    near("a cold exhaust looks as warm as the board", v.get("egt"), 29.8, 1.5)
    near("board temperature", v.get("t_board"), 29.8, 0.3)
    near("knob", v.get("v_control"), 7.0, 0.05)
    near("engine stands", v.get("rpm"), 0.0, 1.0)
    check("no text about missing chips", not e.texts, e.texts)
    e.parameters()
    check("all settings", len(e.params) == struct.unpack("<H", e.hello[1:3])[0], len(e.params))
    check("standards of this board", e.params["pump.pwm_khz"][1] == 25 and e.params["separator.i_max"][1] == 12, e.params["pump.pwm_khz"])
    e.quiet("start")
    e.close()


def turn(name, what, rpm, values=()):
    """A test of a single part: 3 the pump and 4 the separator, at 0.4 of the full speed"""
    e = ready(values)
    e.action(6, what, 0.4)
    e.wait(1.6)
    s = e.state()
    near(name + " turns", float(s[name]), rpm, 0.03 * rpm)
    near("and the station sees it", e.signals.get("rpm_" + name), rpm, 0.03 * rpm)
    check("only this bridge", s["bridges"] == ("010" if name == "pump" else "001"), s)
    check("valve closed, converter off", s["FUEL_VALVE"] + s["IGNITION"] + s["converter"] == "000", s)
    e.action(6, 0.0, 0.0)
    e.wait(0.3)
    check("off again", e.state()["bridges"] == "000", e.state())
    check("no text", not e.texts, e.texts)
    e.quiet(name)
    e.close()


SIX = [("rpm_max", 12000.0), ("mode", 1.0)]          # the other way round would be refused for a moment


def test_pump_foc():
    turn("pump", 3.0, 10000)


def test_separator_foc():
    turn("separator", 4.0, 12000)


def test_pump_sixstep():
    turn("pump", 3.0, 4800, [("pump." + k, v) for k, v in SIX + [("full_rpm", 12000.0)]])


def test_separator_sixstep():
    turn("separator", 4.0, 4800, [("separator." + k, v) for k, v in SIX])


def test_both():
    """Both at once, as with a running engine: that needs its speed, and this board cannot measure it without the
    starter. So the program is told the two speeds directly"""
    e = ready()
    e.poke(e.symbol["jl_motor_stop"] & ~1, 0x4770, "Word")   # bx lr: nobody stops them
    for motor in (0, 1):
        at = e.symbol["motor"] + motor * offset("motor/jl_motor.h", "sizeof(jl_motor)", None)
        for member, value in (("t", 0), ("target", struct.unpack("<I", struct.pack("<f", 9000.0 + 3000 * motor))[0]),
                              ("ctrl", offset("motor/jl_motor.h", "JL_CTRL_SPEED", None)), ("state", offset("motor/jl_motor.h", "JL_MOTOR_OFFSET", None))):
            e.poke(at + offset("motor/jl_motor.h", "jl_motor", member), value, "DoubleWord" if member in ("t", "target") else "Byte")
    e.wait(1.6)
    s = e.state()
    near("pump", float(s["pump"]), 9000, 300)
    near("separator", float(s["separator"]), 12000, 400)
    check("both bridges", s["bridges"] == "011", s)
    check("in time", not e.texts, e.texts)
    late = [int(e.command(f"sysbus ReadDoubleWord {e.symbol['late_seen']}").split()[-1], 16)]
    check("never too late", late == [0], late)
    e.quiet("both")
    e.close()


def test_identify():
    """R, L and the flux are measured"""
    e = ready([("pump.r", 0.09), ("pump.ld", 60e-6), ("pump.lq", 60e-6), ("pump.flux", 0.0016)])
    BUSY, DONE = (offset("ecu_app.h", x, None) for x in ("ECU_TS_BUSY", "ECU_TS_DONE"))
    e.action(3, 3.0, 1.0)
    for _ in range(30):
        e.wait(0.2)
        if e.tune and e.tune[1] != BUSY:
            break
    check("it has finished", e.tune and e.tune[1] == DONE, (e.tune, e.texts, e.state()))
    e.ask(0x88, struct.pack("<Bff", 5, 0, 0), 0.1)
    e.parameters()
    near("resistance", e.params["pump.r"][1], 0.05, 0.006)
    near("inductance d", e.params["pump.ld"][1], 30e-6, 4e-6)
    near("inductance q", e.params["pump.lq"][1], 30e-6, 4e-6)
    near("flux", e.params["pump.flux"][1], 0.001, 0.0001)
    e.quiet("identify")
    e.close()


def test_bench():
    """What is allowed without an engine, and what this board cannot do"""
    IGNITER, PUMP, CONVERTER, PASS, GATES = 1, 3, 5, 6, 7
    e = ready()
    test = lambda what, value=0.0: (e.acks.clear(), e.action(6, what, value), e.acks[-1][1] if e.acks else None)[2]
    for what in (CONVERTER, PASS, GATES):
        check("not on this board", test(what) == 1 and "V6.1" in e.acks[-1][2], (what, e.acks))
    for m, name in ((1, "pump"), (2, "separator")):
        check("gates of the " + name, test(GATES + m) == 0, e.acks)
        e.wait(0.1)
        s = e.state()
        check("only this bridge", s["bridges"] == ("010" if m == 1 else "001") and s["converter"] == "0", s)
        check("nothing turns", abs(float(s[name])) < 30, s)
        test(0)
        e.wait(0.05)
        check("off", e.state()["bridges"] == "000", e.state())
    e.change("separator.pwm_khz", 20.0)
    e.wait(0.1)
    check("two frequencies are refused", test(PUMP, 0.3) == 1 and "settings" in e.acks[-1][2], (e.acks, e.texts))
    e.wait(0.2)
    check("nothing turns with them", e.state()["bridges"] == "000", e.state())
    test(0)
    e.change("separator.pwm_khz", 25.0)
    e.change("engine.confirmed", 1.0)
    e.ask(0x86, struct.pack("<Bf", 2, 0.0), 0.1)
    e.wait(0.3)
    s = e.state()
    check("no start: the starter is not driven", s["bridges"] + s["FUEL_VALVE"] + s["IGNITION"] == "00000", s)
    check("and it is said", any("does not drive the starter" in t for t in e.texts), e.texts)
    e.quiet("bench")
    e.close()


def test_sensors():
    e = Ecu()
    e.set("cit_gain", 21)                        # with R144 = 20 k
    e.set("ohm", 107.79)
    e.set("egt", 600)
    e.run(0.9)
    e.connect()
    e.wait(0.8)
    near("exhaust", e.signals.get("egt"), 600, 8)
    near("inlet", e.signals.get("t_inlet"), 20.0, 0.6)
    e.set("ohm", 80.31)
    e.set("egt", 900)
    e.wait(0.8)
    near("cold inlet", e.signals.get("t_inlet"), -50.0, 0.8)
    near("hot exhaust", e.signals.get("egt"), 900, 8)
    e.set("rpm", 20000)
    e.wait(0.6)
    e.action(6, 7.0 + 1)
    check("the engine turns: no tests", e.acks[-1][1] == 1 and "standing still" in e.acks[-1][2], e.acks)
    e.set("rpm", 0)
    e.set("egt", 1000)                           # the amplifier ends at about 960 degrees
    e.wait(0.8)
    e.action(6, 3.0, 0.3)
    check("too hot to be measured", e.acks[-1][1] == 1 and "temperature" in e.acks[-1][2], e.acks)
    e.quiet("sensors")
    e.set("open_tc", 1)
    e.set("no_eeprom", 1)
    e.control = 0.0
    e.wait(0.8)
    e.action(6, 3.0, 0.3)
    e.wait(0.3)
    check("no fuel pump without a temperature", e.acks[-1][1] == 1 and "temperature" in e.acks[-1][2] and e.state()["bridges"] == "000", e.acks)
    e.close()


def test_supply():
    """The battery breaks down while the pump turns"""
    e = ready()
    e.action(6, 3.0, 0.4)
    e.wait(0.8)
    check("the pump turns", float(e.state()["pump"]) > 5000, e.state())
    e.set("battery", 9.0)
    e.wait(0.1)
    s = e.state()
    check("bridge and 10 V are off", s["bridges"] + s["GATE_10V_EN"] == "0000", s)
    e.wait(0.3)
    e.set("battery", 11.0)
    e.wait(0.4)
    check("not yet on again", e.state()["GATE_10V_EN"] == "0", e.state())
    e.set("battery", 24.0)
    e.wait(0.5)
    s = e.state()
    check("on again", s["GATE_10V_EN"] == "1", s)
    e.close()


def test_station_lost():
    e = ready()
    e.action(6, 4.0, 0.4)
    e.wait(0.8)
    check("the separator turns", float(e.state()["separator"]) > 5000, e.state())
    e.control = None                             # the page is closed: nothing may go on turning
    e.wait(2.0)
    check("it stops without the station", e.state()["bridges"] == "000", e.state())
    e.quiet("station")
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


def test_update():
    e = Ecu()
    e.run(0.9)
    e.connect()
    e.ask(0x89, b"\x07")
    old = e.about[0]
    upload(e, image("test 2"))
    e.ask(0x8B, b"\x03")
    back(e, 6)
    check("the new program runs, on trial", e.about[:2] == ["test 2", old] and e.program[1] == 7, (e.program, e.about))
    e.quiet("update")
    e.close()


if __name__ == "__main__":
    main(globals())
