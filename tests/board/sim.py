"""Runs the program for a board in the simulator Renode and talks to it like the web station."""
import atexit, csv, os, re, socket, struct, subprocess, tempfile, time

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.join(here, "../..")


def crc16(data):
    c = 0xFFFF
    for b in data:
        c ^= b << 8
        for _ in range(8):
            c = (c << 1 ^ 0x1021 if c & 0x8000 else c << 1) & 0xFFFF
    return c


def frame(kind, data=b"", seq=0):
    body = struct.pack("<BBH", kind, seq, len(data)) + data
    return b"\xA5\x5A" + body + struct.pack("<H", crc16(body))


def frames(raw):
    """All good frames in some bytes, and the bytes at the end that may be the start of one"""
    out, i = [], 0
    while i < len(raw):
        if raw[i:i + 2] == b"\xA5\x5A"[:len(raw) - i]:
            if i + 6 > len(raw):
                break
            kind, _, n = struct.unpack("<BBH", raw[i + 2:i + 6])
            if n <= 512:
                if i + 8 + n > len(raw):
                    break
                if struct.unpack("<H", raw[i + 6 + n:i + 8 + n])[0] == crc16(raw[i + 2:i + 6 + n]):
                    out.append((kind, raw[i + 6:i + 6 + n]))
                    i += 8 + n
                    continue
        i += 1
    return out, raw[i:]


def port_of(pad):
    bank, n = pad.replace("GPIO_", "").rsplit("_", 1)
    n = int(n)
    if bank == "EMC":
        return (4, n) if n < 32 else (3, n - 14)
    return {"AD_B0": (1, n), "AD_B1": (1, n + 16), "B0": (2, n), "B1": (2, n + 16), "SD_B0": (3, n + 12), "SD_B1": (3, n)}[bank]


def tables(kind):
    pins, adc = [], []
    for r in csv.DictReader(open(os.path.join(root, "hardware", kind, "pins.csv"))):
        port, bit = port_of(r["pad"])
        pins.append(f"{r['signal']}={port}.{bit}")
        m = re.match(r"ADC(\d+)_IN(\d+)", r["function"])
        if m:
            adc += [f"{unit}.{m[2]}={r['signal']}" for unit in m[1]]
    return ",".join(pins), ",".join(adc)


class Board:
    def __init__(self, renode, elf):
        self.dir = tempfile.TemporaryDirectory()
        with socket.socket() as s:
            s.bind(("127.0.0.1", 0))
            port = s.getsockname()[1]
        self.process = subprocess.Popen([renode, "--disable-xwt", "--plain", "-P", str(port), "--config", os.path.join(self.dir.name, "config")],
                                        stdout=open(os.path.join(self.dir.name, "log"), "w"), stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
        for _ in range(300):
            try:
                self.link = socket.create_connection(("127.0.0.1", port), 1)
                break
            except OSError:
                time.sleep(0.1)
        self.marks = 0
        self.kind = "v61" if "v61" in os.path.basename(elf) else "v7"
        self.station = 1 if self.kind == "v61" else 3      # its serial port
        self.at = {1: 0, 3: 0}
        self.link.settimeout(1)
        greeting = b""
        while b"(monitor)" not in greeting:              # what comes too early is lost
            try:
                self.link.sendall(b"version\n")
                greeting += self.link.recv(65536)
            except socket.timeout:
                pass
        try:                                             # late answers
            while True:
                self.link.recv(65536)
        except socket.timeout:
            pass
        self.link.settimeout(100)
        atexit.register(self.close)
        pins, adc = tables(self.kind)
        loader = os.path.join(os.path.dirname(os.path.abspath(elf)), "loader" + os.path.splitext(elf)[1])      # both are on the board
        header = subprocess.run(["arm-none-eabi-readelf", "-x", ".boot", "-x", "BOOT_TABLE", loader], capture_output=True, text=True).stdout
        line = re.search(r"0x70001000 (\w{8}) (\w{8})", header)
        if line[1] != "d1002041":
            raise SystemExit("the boot table is not where the boot program looks for it")
        vectors = struct.unpack("<I", bytes.fromhex(line[2]))[0]
        # The flash is erased, that is 0xFF, before the programmer writes the same files as on a real board
        erased = os.path.join(self.dir.name, "erased")
        open(erased, "wb").write(b"\xff" * 0x400000)
        hexfile = os.path.splitext(elf)[0] + ".hex"
        load = [f"sysbus LoadHEX @{os.path.abspath(hexfile)}"] if elf.endswith(".elf") else [f"sysbus LoadELF @{os.path.abspath(elf)}", f"sysbus LoadELF @{loader}"]
        for c in ("logLevel 3", "emulation SetGlobalQuantum \"0.0001\"", f"include @{here}/board.cs", f"mach create \"{self.kind}\"", "using sysbus",
                  f"machine LoadPlatformDescription @{here}/rt1064.repl", f"gpio1 Pins \"{pins}\"", f"gpio1 Channels \"{adc}\"", f"gpio1 Set \"v61\" {int(self.kind == 'v61')}",
                  f"sysbus LoadBinary @{erased} 0x70000000", *load, f"cpu VectorTableOffset {vectors}",
                  f"macro reset \"cpu VectorTableOffset {vectors}\"",
                  f"lpuart3 CreateFileBackend @{self.dir.name}/uart3 true", f"lpuart1 CreateFileBackend @{self.dir.name}/uart1 true"):
            answer = self.command(c)
            if "rror" in answer or "ould not" in answer or "No such" in answer:
                raise SystemExit(c[:60] + "\n" + answer)

    def command(self, text):
        sent = text.strip()
        self.marks += 1
        mark = f"mark{self.marks}."
        self.link.sendall((text + "\n" + f"echo \"{mark}\"\n").encode())
        got = b""
        while got.count(mark.encode()) < 2 or not got.endswith(b") "):      # the first is the echo of the command
            piece = self.link.recv(65536)
            if not piece:
                raise SystemExit("the simulator has ended: " + open(os.path.join(self.dir.name, "log")).read()[-3000:])
            got += piece
        text = re.sub(rb"\x1b\[[0-9;?]*[a-zA-Z]", b"", got).decode(errors="replace").replace("\r", "")
        lines = [x for x in text.split("\n") if x.strip() and mark not in x and not re.match(r"^\(\w+\) ", x)
                 and x.strip() != sent]
        return "\n".join(lines)

    def run(self, seconds):
        self.command(f"emulation RunFor \"{seconds}\"")

    def send(self, data, port=0):
        port = port or self.station
        for i in range(0, len(data), 32):
            for b in data[i:i + 32]:
                self.command(f"lpuart{port} WriteChar {b}")
            self.run(0.001)

    def bulk(self, data, port=0):
        """Many bytes at the full speed of the line; time has to pass after it"""
        port = port or self.station
        path = os.path.join(self.dir.name, "bulk")
        open(path, "wb").write(data)
        self.command(f"gpio1 Serial \"sysbus.lpuart{port}\" \"{path}\"")

    def load(self, data, address):
        path = os.path.join(self.dir.name, "load")
        open(path, "wb").write(data)
        self.command(f"sysbus LoadBinary @{path} {address}")

    def received(self, port=0):
        port = port or self.station
        path = os.path.join(self.dir.name, f"uart{port}")
        raw = open(path, "rb").read()[self.at[port]:] if os.path.exists(path) else b""
        self.at[port] += len(raw)
        return raw

    def set(self, name, value):
        self.command(f"gpio1 Set \"{name}\" {value}")

    def low(self, pin, on):
        self.command(f"gpio1 Low \"{pin}\" {'true' if on else 'false'}")

    def state(self):
        text = self.command("gpio1 State")
        return dict(x.split("=") for x in text.split() if "=" in x)

    def problems(self):
        return self.command("gpio1 Problems").strip().strip("'\"")

    def close(self):
        atexit.unregister(self.close)
        self.process.kill()
        self.process.wait()
        self.dir.cleanup()
