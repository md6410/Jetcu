#!/usr/bin/env python3
"""Tests common/keil/finish.ps1: test_finish.py <PowerShell> <folder of build.py> <jetcu_v7 or another one>. The same file as
from image.py for a good program, and an error for every kind of broken one."""
import os
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

root = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))
script = os.path.join(root, "firmware/board/common/keil/finish.ps1")
shell, built, program = sys.argv[1:4]
work = tempfile.TemporaryDirectory()
env = {**os.environ, "DOTNET_SYSTEM_GLOBALIZATION_INVARIANT": "1", "POWERSHELL_TELEMETRY_OPTOUT": "1"}


def run(name, data, *more):
    file = os.path.join(work.name, name + ".axf")
    open(file, "wb").write(data)
    r = subprocess.run([shell, "-NoProfile", "-File", script, file, *more], capture_output=True, text=True, env=env)
    return r.returncode, r.stdout + r.stderr, file


def u32(d, at):
    return struct.unpack_from("<I", d, at)[0]


class Elf:
    def __init__(self, name):
        self.d = bytearray(open(os.path.join(built, name), "rb").read())
        first, each, count = u32(self.d, 28), *struct.unpack_from("<HH", self.d, 42)
        self.parts = [first + i * each for i in range(count)]

    def at(self, address):                                       # place in the file of an address in the flash
        for p in self.parts:
            if u32(self.d, p) == 1 and u32(self.d, p + 12) <= address < u32(self.d, p + 12) + u32(self.d, p + 16):
                return u32(self.d, p + 4) + address - u32(self.d, p + 12)

    def set(self, address, value):
        struct.pack_into("<I", self.d, self.at(address), value)
        return self

    def symbol(self, name, change):
        s = u32(self.d, 32)
        each, count, _ = struct.unpack_from("<HHH", self.d, 46)
        for h in range(s, s + each * count, each):
            if u32(self.d, h + 4) == 2:
                text = u32(self.d, s + u32(self.d, h + 24) * each + 16)
                for e in range(u32(self.d, h + 16), u32(self.d, h + 16) + u32(self.d, h + 20), 16):
                    a = text + u32(self.d, e)
                    if self.d[a:self.d.index(0, a)] == name.encode():
                        change(self.d, e, a)
                        return self
        raise SystemExit(name + " is not there")


def move(d, e, a):
    struct.pack_into("<I", d, e + 4, 0x70030001)


def rename(d, e, a):
    d[a] = ord("X")


P, L = (lambda: Elf(program + ".axf")), (lambda: Elf("loader.axf"))
FLASH = 0x70020000


def missing(elf, address):
    for p in elf.parts:
        if u32(elf.d, p + 12) == address:
            struct.pack_into("<I", elf.d, p, 0)
    return elf


broken = {
    "vector table": P().set(FLASH + 0x400, 0x20020000), "first vector": P().set(FLASH + 0x404, 0x70020801),
    "no head": P().set(FLASH, 0), "head for another place": P().set(FLASH + 12, 0x70000000), "head is missing": missing(P(), FLASH),
    "flash driver in the flash": P().symbol("jl_rt_flash_write", move), "motor control in the flash": P().symbol("jl_motor_step", move),
    "no Reset_Handler": P().symbol("Reset_Handler", rename), "wrong copy": P().symbol("Load$$FAST$$Base", move),
    "no boot header": L().set(0x70000000, 0), "wrong boot table": L().set(0x70001004, 0x70020400), "boot table from elsewhere": L().set(0x70001014, 0),
    "journal in use": L().set(0x70010100, 1), "no journal": missing(L(), 0x70010000), "loader without a flash driver": L().symbol("jl_rt_flash_erase", move),
}
bad = 0


def check(ok, what, text=""):
    global bad
    if not ok:
        bad += 1
        print("wrong:", what, text)


def try_broken(item):
    name, elf = item
    return name, run(name.replace(" ", "_"), bytes(elf.d))


with ThreadPoolExecutor(4) as pool:
    for name, (code, text, file) in pool.map(try_broken, broken.items()):
        check(code == 1 and "Do NOT load" in text and not os.path.exists(file[:-4] + ".ecu"), name, text)
code, text, _ = run("cut", bytes(P().d[:200000]))
check(code == 1, "a file that ends too early", text)
code, text, _ = run("text", b"hello" * 100)
check(code == 1, "another file", text)
code, text, _ = run("loader", bytes(L().d))
check(code == 0 and "Loader: good" in text, "the loader", text)

# The same version by image.py; and a second time over the finished file
version = "2026-12-24 test"
code, text, file = run("good", bytes(P().d), "-Version", version)
check(code == 0, "a good program", text)
raw, ours = os.path.join(work.name, "raw"), os.path.join(work.name, "ours")
subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", "--gap-fill", "0xFF", file, raw], check=True)
d = bytearray(open(raw, "rb").read())
d[4:12] = bytes(8)
open(raw, "wb").write(d)
subprocess.run([sys.executable, os.path.join(root, "firmware/lib/update/image.py"), raw, ours], check=True, stdout=subprocess.DEVNULL)
ecu = open(file[:-4] + ".ecu", "rb").read()
check(ecu == open(ours, "rb").read(), "not the same as from image.py")
check(ecu[32:64] == version.encode().ljust(32, b"\0"), "version in the head")
finished = open(file, "rb").read()
place = P().at(FLASH)
check(finished[:place] + finished[place + 64:] == P().d[:place] + P().d[place + 64:], "something else than the head was changed")
code, text, file = run("again", finished, "-Version", version)
check(code == 0 and open(file, "rb").read() == finished, "a second time", text)
code, text, file = run("long", finished, "-Version", "x" * 50)
check(code == 0 and open(file[:-4] + ".ecu", "rb").read()[32:64] == b"x" * 31 + b"\0", "a long version", text)
code, text, file = run("own version", finished)
check(code == 0 and open(file[:-4] + ".ecu", "rb").read()[32:34] == b"20", "a version of its own, and a name with a space", text)
print(f"finish.ps1: {len(broken) + 9} cases, {bad} wrong")
sys.exit(bool(bad))
