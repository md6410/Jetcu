#!/usr/bin/env python3
"""Compares the netlist KiCad reads from the drawn schematic with the intended connections and with pins.csv.

Needs kicad-cli (KiCad 7 or newer). Without it the check is skipped with a message.
"""
import csv
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
V7 = os.path.join(HERE, "..", "hardware", "v7")
SAME = {"+3.3VA": "+3V3A"}


def netlist(path):
    """{(part, pin): net} and all designators from a KiCad netlist."""
    with open(path) as f:
        t = f.read()
    nets, i = {}, t.index("(nets")
    for m in re.finditer(r'\(net \(code "[^"]*"\) \(name "([^"]*)"\)|\(node \(ref "([^"]*)"\) \(pin "([^"]*)"\)', t[i:]):
        if m[1] is not None:
            name = m[1].rsplit("/", 1)[-1]
            full = m[1]
        else:
            nets[m[2], m[3]] = (SAME.get(name, name), full)
    refs = re.findall(r'\(comp \(ref "([^"]*)"\)', t[:i])
    return nets, refs


def compare(nets, want, pins, refs=(), mcu="U800"):
    err = []
    for name in sorted({n for n in want.values() if n[0] == "."}):
        # A net without a name on the drawing: its pins, and only those, have to be joined.
        members = {k for k, n in want.items() if n == name}
        on = {nets.get(k, ("?", "missing %s %s" % k))[1] for k in members}
        others = {k for k, (_, f) in nets.items() if f in on} - members
        if len(on) != 1 or others:
            err.append("%s: pins on %s, others %s" % (name, sorted(on), sorted(others)))
    for k, n in sorted(want.items()):
        if n[0] == ".":
            continue
        got = nets.get(k)
        if not got:
            err.append("%s pin %s: not in the netlist, should be on %s" % (k + (n,)))
        elif got[0] != n:
            err.append("%s pin %s: on %s, should be on %s" % (k + (got[0], n)))
    for k, (n, _) in sorted(nets.items()):
        if k not in want and not n.startswith("unconnected-"):
            err.append("%s pin %s: on %s, not intended" % (k + (n,)))
    # One name must be one net, also across sheets.
    full = {}
    for n, f in nets.values():
        full.setdefault(n, set()).add(f)
    err += ["%s: split into %s" % (n, sorted(f)) for n, f in sorted(full.items()) if len(f) > 1]
    if len(set(refs)) != len(refs):
        err.append("designators used twice: %s" % sorted({r for r in refs if refs.count(r) > 1}))
    count = {}
    for n, _ in nets.values():
        count[n] = count.get(n, 0) + 1
    err += ["%s: only one pin" % n for n, c in sorted(count.items()) if c == 1 and not n.startswith("unconnected-")]
    for p in pins:
        got = nets.get((mcu, p["ball"]), ("nothing",))[0]
        if got != p["signal"]:
            err.append("processor ball %s: on %s, pins.csv says %s" % (p["ball"], got, p["signal"]))
    return err


def main():
    cli = shutil.which("kicad-cli")
    if not cli:
        print("kicad-cli not found, schematic not checked")
        return 0
    with tempfile.TemporaryDirectory() as d:
        out = os.path.join(d, "n.net")
        r = subprocess.run([cli, "sch", "export", "netlist", "-o", out, os.path.join(V7, "kicad", "jetcu_v7.kicad_sch")], capture_output=True, text=True)
        if not os.path.exists(out):
            print(r.stdout + r.stderr)
            return 1
        nets, refs = netlist(out)
    with open(os.path.join(V7, "kicad", "intended_nets.csv"), newline="") as f:
        want = {(r["part"], r["pin"]): r["net"] for r in csv.DictReader(f)}
    with open(os.path.join(V7, "pins.csv"), newline="") as f:
        pins = list(csv.DictReader(f))
    err = compare(nets, want, pins, refs)
    for e in err:
        print("ERROR", e)
    print("%d parts, %d connected pins, %d nets, %d problems" % (len(refs), len(want), len({f for _, f in nets.values() if not f.startswith("unconnected-")}), len(err)))
    return 1 if err else 0


if __name__ == "__main__":
    sys.exit(main())
