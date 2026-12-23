#!/usr/bin/env python3
"""Extract the component list and the netlist from the Altium files, without Altium.

    pip install olefile
    python3 tools/altium_extract.py hardware/JetcuV6.1 hardware/netlist

Writes components.csv (one row per placed part) and nets.csv (one row per net).
Nets come from the PCB, which is what gets manufactured. Values come from the
schematic, because the PCB stores only the comment text.
"""
import collections
import csv
import glob
import os
import re
import struct
import sys

import olefile


def parse_props(raw):
    text = raw.rstrip(b"\0").decode("latin1")
    return {k.upper(): v for k, v in (kv.split("=", 1) for kv in text.split("|") if "=" in kv)}


def schematic_records(path):
    data = olefile.OleFileIO(path).openstream("FileHeader").read()
    pos, out = 0, []
    while pos + 4 <= len(data):
        size, kind = struct.unpack_from("<H", data, pos)[0], data[pos + 3]
        if kind == 0:
            out.append(parse_props(data[pos + 4:pos + 4 + size]))
        pos += 4 + size
    return out


def schematic_values(folder):
    """{(sheet file, designator): value text}"""
    values = {}
    for path in sorted(glob.glob(os.path.join(glob.escape(folder), "*.SchDoc"))):
        records = schematic_records(path)[1:]
        parts = {str(i): {} for i, r in enumerate(records) if r.get("RECORD") == "1"}
        for r in records:
            owner = r.get("OWNERINDEX")
            if owner not in parts:
                continue
            if r.get("RECORD") == "34":
                parts[owner]["ref"] = r.get("TEXT", "")
            elif r.get("RECORD") == "41":
                parts[owner][r.get("NAME", "").lower()] = r.get("TEXT", "")
        sheet = os.path.splitext(os.path.basename(path))[0]
        for p in parts.values():
            value = p.get("value") or p.get("comment", "")
            volt = p.get("volt") or p.get("voltage") or ""
            values[(sheet, p.get("ref"))] = (value + " " + volt).strip()
    return values


def pcb_table(ole, stream):
    data, pos, out = ole.openstream(stream).read(), 0, []
    while pos + 4 <= len(data):
        size = struct.unpack_from("<I", data, pos)[0]
        out.append(parse_props(data[pos + 4:pos + 4 + size]))
        pos += 4 + size
    return out


def pcb_pads(ole):
    data, pos = ole.openstream("Pads6/Data").read(), 0
    while pos < len(data):
        if data[pos] != 2:
            raise ValueError(f"unexpected record {data[pos]} in Pads6 at {pos}")
        pos += 1
        blocks = []
        for _ in range(6):
            size = struct.unpack_from("<I", data, pos)[0]
            blocks.append(data[pos + 4:pos + 4 + size])
            pos += 4 + size
        net, _, component = struct.unpack_from("<HHH", blocks[4], 3)
        yield component, blocks[0][1:].decode("latin1"), net


def main(source, target):
    values = schematic_values(source)
    sheets = {s for s, _ in values}
    ole = olefile.OleFileIO(glob.glob(os.path.join(glob.escape(source), "*.PcbDoc"))[0])
    components, nets = pcb_table(ole, "Components6/Data"), pcb_table(ole, "Nets6/Data")
    pads = collections.defaultdict(list)
    for component, number, net in pcb_pads(ole):
        pads[component].append((number, nets[net]["NAME"] if net < len(nets) else ""))

    # A sheet used more than once gives parts with the same designator. "path"
    # plus an index keeps them apart.
    seen, rows, by_net = collections.Counter(), [], collections.defaultdict(set)
    for i, c in enumerate(components):
        ref, path = c.get("SOURCEDESIGNATOR", "?"), c.get("SOURCEHIERARCHICALPATH", "")
        leaf = re.sub(r"^U_", "", path.split("\\")[-1])
        if leaf not in sheets and leaf.startswith("Half-Bridge IPB044N15N"):
            leaf = "Half-Bridge IPB044N15N5"
        seen[(path, ref)] += 1
        name = f"{ref}#{seen[(path, ref)]}"
        mm = [round(float(c[a].replace("mil", "")) * 0.0254, 2) for a in ("X", "Y")]
        rows.append([path, name, c.get("SOURCELIBREFERENCE", ""), values.get((leaf, ref), ""),
                     c.get("PATTERN", ""), c.get("LAYER", ""), *mm,
                     " ".join(f"{n}={t or 'NC'}" for n, t in pads[i])])
        for number, net in pads[i]:
            if net:
                by_net[net].add(f"{path.replace('Main', '', 1).lstrip(chr(92))}/{name}.{number}")

    os.makedirs(target, exist_ok=True)
    with open(os.path.join(target, "components.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["sheet", "part", "library", "value", "footprint", "layer", "x_mm", "y_mm", "pads"])
        w.writerows(sorted(rows))
    with open(os.path.join(target, "nets.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["net", "pad_count", "pads"])
        w.writerows([n, len(p), " ".join(sorted(p))] for n, p in sorted(by_net.items()))
    print(f"{len(rows)} components, {len(by_net)} nets")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
