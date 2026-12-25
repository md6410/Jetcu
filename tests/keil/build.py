#!/usr/bin/env python3
"""Builds the Keil project of a board without Keil: build.py <v7|v61> <folder> [renode]

Reads files and options from it, compiles with clang, which Arm Compiler 6 is made
from, and turns rt1064.sct into a script for the GNU linker. This proves that the code works
with that compiler and that every address, region and name fits together. It does not prove
that armlink understands the scatter file.

renode: without VMINNM and VMAXNM, which the Cortex-M7 has and the simulator Renode 1.15 does not."""
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as xml
from concurrent.futures import ThreadPoolExecutor

root = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))
keil = os.path.join(root, "firmware/board", sys.argv[1], "keil")
out = os.path.abspath(sys.argv[2])
CPU = f"--target=arm-none-eabi -mcpu=cortex-m7 -mfpu={'vfpv4-d16' if 'renode' in sys.argv[3:] else 'fpv5-d16'} -mfloat-abi=hard".split()
# What µVision adds by itself for the settings of the project; the version is only looked at with #ifdef
KEIL = "-std=c99 -funsigned-char -fshort-enums -fshort-wchar -ffunction-sections -gdwarf-4 -D__ARMCC_VERSION=6220000 -Werror".split()
KINDS = {"+RO": ".text .text.* .rodata .rodata.* .ARM.exidx*", "+RW": ".data .data.*", "+ZI": ".bss .bss.* COMMON"}


def path(p):
    p = os.path.normpath(os.path.join(keil, p.replace("\\", "/")))
    if not os.path.exists(p):
        raise SystemExit("the project names a file that is not there: " + p)
    return p


def linker_script(sct, defines, copies):
    text = subprocess.run(["clang", *CPU, "-E", "-P", "-x", "c", *defines, "-"], input=open(sct).read().split("\n", 1)[1],
                          capture_output=True, text=True, check=True).stdout
    text = re.sub(r";.*", "", text)
    regions = []
    for load in re.finditer(r"(\w+)\s+(0x\w+)\s+(0x\w+)\s*\{((?:[^{}]|\{[^{}]*\})*)\}", text):
        place, first = int(load[2], 16), True
        for r in re.finditer(r"(\w+)\s+(0x\w+)\s*(FIXED|EMPTY|UNINIT|)\s*(0x\w+|)\s*\{([^{}]*)\}", load[4]):
            files = re.findall(r"(\S+)\s*\(([^,)]+)(?:,\s*\+FIRST)?\)", r[5])
            regions.append((r[1], int(r[2], 16), r[3], int(r[4], 16) if r[4] else 0, files, place if first else None, int(load[3], 16) + place))
            first = False
    # Like armlink: names of sections and files before .ANY
    order = sorted(regions, key=lambda r: any(f == ".ANY" for f, _ in r[4]))
    names = {r[0]: i for i, r in enumerate(regions)}
    memory = "".join(f"\tM{i} : ORIGIN = {r[1]:#x}, LENGTH = {r[3] or r[6] - r[1]:#x}\n" for i, r in enumerate(regions))
    body, load_end = "", None
    for name, start, kind, size, files, load, _ in order:
        zero = kind in ("EMPTY", "UNINIT") or any(s == "+ZI" or s.startswith(".bss") for _, s in files)
        inner = "\n".join("\t\tKEEP(*(%s))" % s if not s.startswith("+") else "\t\t%s(%s)" % ("*" if f == ".ANY" else "*" + f, KINDS[s]) for f, s in files)
        if kind == "EMPTY":
            inner = f"\t\t. += {size:#x};"
        at = "" if zero or start >= 0x70000000 else " AT > FLASH_COPY"
        body += f'\t{name} {start:#x}{" (NOLOAD)" if zero else ""} : {{\n\t\t"Image$${name}$$Base" = .; "Image$${name}$$ZI$$Base" = .;\n{inner}\n' \
                f'\t\t"Image$${name}$$Limit" = .; "Image$${name}$$ZI$$Limit" = .;\n\t}} > M{names[name]}{at}\n\t"Load$${name}$$Base" = LOADADDR({name});\n'
    # What is copied into the RAM comes right after the code, as in the load region of armlink
    memory += f"\tFLASH_COPY : ORIGIN = {copies:#x}, LENGTH = 0x20000\n"
    return "MEMORY {\n" + memory + "}\nENTRY(Reset_Handler)\nSECTIONS {\n" + body + "\t/DISCARD/ : { *(.boot_*) *(.image_head) *(.comment) *(.ARM.attributes) }\n}\n"


for t in xml.parse(os.path.join(keil, f"jetcu_{sys.argv[1]}.uvprojx")).getroot().iter("Target"):
    name = t.findtext(".//OutputName")
    folder = os.path.join(out, name + ".o")
    os.makedirs(folder, exist_ok=True)
    c, ld = t.find(".//Cads/VariousControls"), t.find(".//LDads")
    if c.findtext("Define"):
        raise SystemExit("a definition in the project that the Makefile does not know")
    flags = CPU + KEIL + c.findtext("MiscControls").split() + ["-I" + path(p) for p in c.findtext("IncludePath").split(";")]
    files = [path(f.text) for f in t.iter("FilePath")]
    objects = [os.path.join(folder, os.path.basename(f)[:-2] + ".o") for f in files]
    with ThreadPoolExecutor(4) as pool:
        for r in pool.map(lambda p: subprocess.run(["clang", *flags, "-c", p[0], "-o", p[1]], capture_output=True, text=True), zip(files, objects)):
            if r.returncode or r.stderr:
                raise SystemExit(r.stderr)
    misc = ld.findtext("Misc")
    script, program = os.path.join(out, name + ".ld"), os.path.join(out, name + ".axf")
    copies = 0x70200000                                          # the first time anywhere, to see how long the code is
    for _ in range(2):
        open(script, "w").write(linker_script(path(ld.findtext("ScatterFile")), re.findall(r'--predefine="(\S+)"', misc), copies))
        # Without any library, as --no_scanlib does it
        r = subprocess.run(["arm-none-eabi-ld", "--gc-sections", "--orphan-handling=warn", "--no-warn-rwx-segments", "-T", script, *objects,
                            "-o", program], capture_output=True, text=True)
        other = [x for x in r.stderr.splitlines() if not re.search(r"orphan section `\.(debug_|note|glue|vfp11|v4_bx|iplt|rel\.iplt|igot)", x)]
        if r.returncode or other:
            raise SystemExit("\n".join(other))
        sections = subprocess.run(["arm-none-eabi-size", "-A", program], capture_output=True, text=True).stdout
        size, start = re.search(r"^TEXT\s+(\d+)\s+(\d+)", sections, re.M).groups()
        copies = (int(size) + int(start) + 7) & ~7
