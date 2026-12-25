"""What the tests of all boards share: the ECU with a web station at its serial line, and programs to load.

The first two arguments of the program are <renode> <jetcu_v7.elf or another one>."""
import binascii, os, struct, subprocess, sys, tempfile, time
import sim

renode, elf = sys.argv[1:3]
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
        self.monitored, self.hello, self.program, self.about = [], None, None, None
        self.control = self.tune = None
        self.gate = "GATE_10V_EN" if self.kind == "v61" else "GATE_12V_EN"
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
            elif kind == 15:
                self.program = struct.unpack("<BBBII", d[:11])
                if len(d) > 11:
                    self.about = [x.decode() for x in d[11:].split(b"\0")[:3]]
            elif kind == 8:
                self.tune = d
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

    def poke(self, address, value, size="DoubleWord"):
        self.command(f"sysbus Write{size} 0x{address:X} 0x{value:X}")

    def jump(self, address):
        """The main program goes on somewhere else. Not from inside an interrupt: that would block the others"""
        for _ in range(200):
            if int(self.command("sysbus ReadDoubleWord 0xE000ED04").split()[-1], 16) & 0x1FF == 0:       # ICSR: active exception
                break
            self.run("0.000003")
        self.command(f"cpu PC {address}")

    def quiet(self, what):
        text = self.problems()
        check(what + ": the simulated hardware complains", text == "none", text)


def offset(header, kind, member):
    """Where a member of a struct is, and the values of names in the headers"""
    fw = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../firmware")
    code = f'#include "{header}"\n#include <stddef.h>\nint x[] = {{ offsetof({kind}, {member}) }};' if member else f'#include "{header}"\nint x[] = {{ {kind} }};'
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(["arm-none-eabi-gcc", "-mcpu=cortex-m7", "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-xc", "-c", "-", "-o", d + "/x.o",
                        *(f"-I{fw}/{x}" for x in ("lib", "core", "app"))], input=code, text=True, check=True)
        subprocess.run(["arm-none-eabi-objcopy", "-Obinary", "-j.data", d + "/x.o", d + "/x"], check=True)
        return struct.unpack("<i", open(d + "/x", "rb").read()[:4])[0]


def image(version, change=None):
    """The same program as another version. change: gets the bytes before the check value is made"""
    data = bytearray(open(os.path.splitext(elf)[0] + ".ecu", "rb").read())
    data[32:64] = version.encode().ljust(32, b"\0")
    if change:
        change(data)
    data[4:8] = struct.pack("<I", binascii.crc32(data[8:]))
    return bytes(data)


def upload(e, data):
    """As the page does it: four pieces on the way, the ECU says what it has"""
    e.ask(0x8B, struct.pack("<BI", 1, len(data)), 0.02)
    check("the transfer begins", e.program and e.program[0] == 1, (e.program, e.about))
    sent, rounds = 0, 0
    while e.program[0] == 1 and rounds < 400:
        piece = b""
        while sent < len(data) and sent < e.program[3] + 4 * 480:
            piece += sim.frame(0x8B, struct.pack("<BI", 2, sent) + data[sent:sent + 480])
            sent = min(sent + 480, len(data))
        if not piece:
            sent = e.program[3]                  # something was lost
        else:
            e.bulk(piece)
            e.run(len(piece) / 92160 + 0.003)
        e.listen()
        rounds += 1
    check("the file has arrived", e.program[0] == 2 and e.program[3] == len(data), (e.program, e.about, rounds))


RUN, FRESH, OLD, JOURNAL = 0x70020000, 0x70120000, 0x70220000, 0x70010000


def later(e, seconds):
    """The clock of the program jumps, but not while the main loop has just read it: that would look like a hanging program"""
    before = ""
    for _ in range(200):
        place = e.command("cpu PC").strip()
        if place == before:                      # it sleeps until the next interrupt
            break
        before = place
        e.run(0.0001)
    else:
        check("the main loop sleeps now and then", False)
    now = int(e.command(f"sysbus ReadDoubleWord {e.symbol['now_ms']}").strip(), 16) + int(1000 * seconds)
    e.poke(e.symbol["loop_ms"], now)
    e.poke(e.symbol["now_ms"], now)


def waiting(e, data):
    """A new program waits in the flash for the next start"""
    e.load(data, FRESH)
    record = struct.pack("<IIBBH", 0x4A4C4A4C, 1, 1, 0, 0)
    e.load(record + struct.pack("<I", binascii.crc32(record)), JOURNAL)


def back(e, seconds):
    """Until the program answers after a restart"""
    e.names, e.signals, e.program = {}, {}, None
    e.run(0.4)
    for _ in range(int(seconds / 0.1)):
        e.run(0.1)
        check("the ESP32 stays on", e.state().get("ESP_EN") != "0")
        e.ask(0x89, b"\x07", 0.02)
        if e.program and e.program[0] == 0:
            return
    check("it answers again", False)


def can():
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


def crash(name, text):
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
    check("the bridge of the pump works", e.state()["bridges"] == "010", e.state())
    if name == "hang":
        e.poke(program, 0xE7FEE7FE)          # b . with the interrupts on
        e.jump(program)
        e.run(0.12)
    elif name == "motor":                    # the interrupt of the motors does not come any more
        e.poke(0xE000E18C, 1 << 118 - 96)
        e.run(0.006)
    else:                                    # an instruction that does not exist
        e.poke(program, 0xDE00DE00)
        e.jump(program)
        e.run(0.001)
    s = e.state()
    check(name + ": bridges and valve off", s["bridges"] == "000" and "1" not in s["FUEL_VALVE"] + s["IGNITION"], s)      # z: just restarted
    e.run(0.05)
    e.received()
    e.raw = b""
    e.run(0.9)
    e.connect()
    e.wait(0.3)
    check("restart after: " + name, any(text in t for t in e.texts), e.texts)
    check("it works again", e.state()[e.gate] == "1")
    e.close()


def watchdog():
    e = Ecu()
    e.run(0.9)
    flash = 0x70000000 + 0x3F0000
    e.poke(flash, 0xE7FEB672)                    # cpsid i; b .
    e.jump(flash)
    e.run(0.7)
    text = e.problems()
    check("the watchdog notices", "watchdog" in text, text)
    e.run(0.8)
    e.connect()
    e.wait(0.2)
    check("and the station hears of it", any("watchdog" in t for t in e.texts), e.texts)
    e.close()


def main(tests):
    names = sys.argv[3:] or [k[5:] for k in tests if k.startswith("test_")]
    for name in names:
        tests["test_" + name]()
    print(f"{os.path.splitext(os.path.basename(elf))[0]} {' '.join(sys.argv[3:]) or 'all'}: {checks} checks, {failures} failures")
    sys.exit(failures != 0)
