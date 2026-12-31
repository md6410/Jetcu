#!/usr/bin/env python3
"""Reads the Altium files of board V7 back, builds the netlist from the drawing and compares it with the KiCad schematic.

Every wire, label, port, sheet entry and pin counts, so a line that misses its pin is found here. The reader itself is
checked with board V6.1: there the PCB file says which pads belong together. Needs olefile (pip install olefile).
"""
import collections
import csv
import glob
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
HW = os.path.join(HERE, "..", "hardware")
ALTIUM = os.path.join(HW, "v7", "altium")


def records(path):
    import olefile
    with olefile.OleFileIO(path) as o:
        d = o.openstream("FileHeader").read()
    i, out = 0, []
    while i + 4 <= len(d):
        n = struct.unpack_from("<I", d, i)[0]
        size, kind = n & 0xFFFFFF, n >> 24
        r = {}
        if not kind:
            for f in d[i + 4:i + 4 + size].rstrip(b"\0").decode("cp1252", "replace").split("|"):
                if "=" in f:
                    k, v = f.split("=", 1)
                    r[k.upper()] = v
        out.append(r)
        i += 4 + size
    return out[1:]


def at(r, x="LOCATION.X", y="LOCATION.Y"):
    return tuple(round(int(r.get(k, 0)) + int(r.get(k + "_FRAC", 0)) / 1e5, 3) for k in (x, y))


class Sheet:
    """Groups of connected things on one sheet. Items: ("pin", part, pin), ("name", net), ("power", net), ("port", name), ("entry", sheet symbol, name)"""
    def __init__(self, path):
        self.rec = rec = records(path)
        self.parts, self.symbols, self.loose = {}, {}, []
        points, wires, labels = collections.defaultdict(list), [], []
        owner = lambda r: int(r.get("OWNERINDEX", 0))
        comps = {i: r for i, r in enumerate(rec) if r.get("RECORD") == "1"}
        for i, r in enumerate(rec):
            t = r.get("RECORD")
            if t == "34" and owner(r) in comps:
                comps[owner(r)]["_REF"] = r.get("TEXT", "")
            elif t == "41" and owner(r) in comps:
                comps[owner(r)]["_" + r.get("NAME", "").upper()] = r.get("TEXT", "")
            elif t == "15":
                self.symbols[i] = r
            elif t == "33":
                self.symbols[owner(r)]["_FILE"] = r["TEXT"]
            elif t == "32":
                self.symbols[owner(r)]["_NAME"] = r["TEXT"]
        for i, c in comps.items():
            self.parts[i] = c
        # Which pads of the footprint belong to a pin of the symbol
        self.pads = {}
        for i, r in enumerate(rec):
            if r.get("RECORD") == "47":
                model = rec[owner(rec[owner(r)])]
                if model.get("ISCURRENT") == "T":
                    self.pads[owner(rec[owner(model)]), r.get("DESINTF")] = [r.get("DESIMP%d" % k) for k in range(int(r.get("DESIMPCOUNT", 0)))]
        for i, r in enumerate(rec):
            t = r.get("RECORD")
            if t == "2":
                c = comps[owner(r)]
                if r.get("OWNERPARTID", "1") not in ("0", "-1", c.get("CURRENTPARTID", "1")) or r.get("OWNERPARTDISPLAYMODE", "0") != c.get("DISPLAYMODE", "0"):
                    continue
                x, y = at(r)
                length = int(r.get("PINLENGTH", 0)) + int(r.get("PINLENGTH_FRAC", 0)) / 1e5
                dx, dy = ((1, 0), (0, 1), (-1, 0), (0, -1))[int(r.get("PINCONGLOMERATE", 0)) & 3]
                points[round(x + dx * length, 2), round(y + dy * length, 2)].append(("pin", owner(r), r.get("DESIGNATOR", "")))
            elif t == "27":
                wires.append([tuple(round(v, 2) for v in at(r, "X%d" % k, "Y%d" % k)) for k in range(1, int(r["LOCATIONCOUNT"]) + 1)])
            elif t == "25":
                labels.append((("name", r["TEXT"]), tuple(round(v, 2) for v in at(r))))
            elif t == "17":
                points[tuple(round(v, 2) for v in at(r))].append(("power", r["TEXT"]))
            elif t == "18":
                x, y = at(r)
                w = int(r["WIDTH"]) + int(r.get("WIDTH_FRAC", 0)) / 1e5
                for q in ((x, y), (x + w, y)):
                    points[round(q[0], 2), round(q[1], 2)].append(("port", r["NAME"]))
            elif t == "16":
                s = self.symbols[owner(r)]
                x, y = at(s)
                d = 10 * int(r.get("DISTANCEFROMTOP", 0)) + int(r.get("DISTANCEFROMTOP_FRAC1", 0)) / 1e4
                points[round(x + (int(s["XSIZE"]) if r.get("SIDE") == "1" else 0), 2), round(y - d, 2)].append(("entry", owner(r), r["NAME"]))
            elif t == "29":
                points[tuple(round(v, 2) for v in at(r))].append(("dot",))
        up = {}

        def find(a):
            up.setdefault(a, a)
            while up[a] != a:
                up[a] = up[up[a]]
                a = up[a]
            return a

        join = lambda a, b: up.__setitem__(find(a), find(b))
        near = 0.02
        def on(q, w):
            return any(min(a[0], b[0]) - near <= q[0] <= max(a[0], b[0]) + near and min(a[1], b[1]) - near <= q[1] <= max(a[1], b[1]) + near for a, b in zip(w, w[1:]))
        for i, w in enumerate(wires):
            for q in points:
                if on(q, w):
                    join(("w", i), ("p", q))
            for j, v in enumerate(wires[:i]):
                if any(on(q, v) for q in (w[0], w[-1])) or any(on(q, w) for q in (v[0], v[-1])):
                    join(("w", i), ("w", j))
        for k, (l, q) in enumerate(labels):
            hit = [i for i, w in enumerate(wires) if on(q, w)]
            if not hit:
                self.loose.append(l[1])
            points["label", k].append(l)
            for i in hit:
                join(("p", ("label", k)), ("w", i))
        names = {}
        for q, items in points.items():
            for it in items:
                if it[0] in ("name", "power", "port"):
                    # Same label, same power port, same port: one net on this sheet
                    if (it[0], it[1]) in names:
                        join(("p", q), names[it[0], it[1]])
                    names.setdefault((it[0], it[1]), ("p", q))
        groups = collections.defaultdict(set)
        for q, items in points.items():
            groups[find(("p", q))] |= {it for it in items if it[0] != "dot"}
        self.groups = [g for g in groups.values() if g]


def compile_(folder, top="Main"):
    """Whole project with hierarchy: parts {path/index: record}, nets [set of (part, pin)], problems."""
    cache, parts, bad, up = {}, {}, [], {}

    def find(a):
        up.setdefault(a, a)
        while up[a] != a:
            up[a] = up[up[a]]
            a = up[a]
        return a

    pins = {}

    def visit(name, path, connect, depth=0):
        if name not in cache:
            cache[name] = Sheet(os.path.join(folder, name + ".SchDoc"))
        s = cache[name]
        if depth == 0 or path.count("/") == depth:
            bad.extend("%s: label %s is on no wire" % (name, l) for l in s.loose)
        for i, r in s.parts.items():
            parts[path, i] = r
        entries, seen = collections.defaultdict(dict), set()
        for k, g in enumerate(s.groups):
            me = (path, k)
            find(me)
            for it in g:
                if it[0] == "pin":
                    pins[(path, it[1]), it[2]] = me
                elif it[0] == "power":
                    up[find(me)] = find(("power", it[1]))
                elif it[0] == "port":
                    seen.add(it[1])
                    if it[1] not in connect:
                        bad.append("%s: port %s has no entry at %s" % (name, it[1], path))
                    else:
                        up[find(me)] = find(connect[it[1]])
                elif it[0] == "entry":
                    entries[it[1]][it[2]] = me
                    if len(g) == 1:
                        bad.append("%s: entry %s of %s is open" % (name, it[2], s.symbols[it[1]]["_NAME"]))
        bad.extend("%s: entry %s has no port" % (path, n) for n in set(connect) - seen)
        for i, r in s.symbols.items():
            visit(r["_FILE"][:-7], path + "/" + r["_NAME"], entries[i], depth + 1)

    visit(top, "", {})
    nets = collections.defaultdict(set)
    for k, g in pins.items():
        nets[find(g)].add(k)
    return parts, list(nets.values()), sorted(set(bad)), cache


def refine(parts, nets):
    """Colours that depend only on the circuit, not on the names. parts: {part: value}, nets: [set of (part, pin)]"""
    of = collections.defaultdict(list)
    for i, n in enumerate(nets):
        for p, pin in n:
            of[p].append((pin, i))
    pc, nc, last = {p: hash(("part", v)) for p, v in parts.items()}, [0] * len(nets), 0
    while True:
        nc = [hash(tuple(sorted((pin, pc[p]) for p, pin in n))) for n in nets]
        pc = {p: hash((parts[p], tuple(sorted((pin, nc[i]) for pin, i in of[p])))) for p in parts}
        now = len(set(nc)) + len(set(pc.values()))
        if now == last:
            return pc, nc
        last = now


def check_v7():
    parts, nets, err, cache = compile_(ALTIUM)
    # One part may be drawn in several pieces (LMV339, RT1064)
    name = {k: ("" if int(r["PARTCOUNT"]) > 2 else k[0], r["_REF"]) for k, r in parts.items()}
    err += ["%s drawn twice" % (k,) for k, n in collections.Counter((name[k], r["CURRENTPARTID"]) for k, r in parts.items()).items() if n > 1]
    a_parts = {}
    for k, r in parts.items():
        a_parts[name[k]] = r["_VALUE"] + (" not fitted" if r.get("_FITTED") == "No" else "")
        shown = r["_COMMENT"].replace("  NOT FITTED", "")
        if shown != r["_VALUE"]:
            err.append("%s shows %s, is %s" % (r["_REF"], shown, r["_VALUE"]))
    a_nets = [{(name[p], pin) for p, pin in n} for n in nets]
    want, value = collections.defaultdict(set), {}
    for r in csv.DictReader(open(os.path.join(HW, "v7", "bom.csv"), newline="")):
        for p in r["parts"].split():
            value[p] = r["value"] + (" not fitted" if r["note"] else "")
    for r in csv.DictReader(open(os.path.join(HW, "v7", "kicad", "intended_nets.csv"), newline="")):
        want[r["net"]].add((r["part"], r["pin"]))
    k_names = sorted(want)
    single = [n for n in a_nets if len(n) > 1]
    # Pins left open on purpose are groups with one pin in the Altium drawing
    ca, na = refine(a_parts, single)
    ck, nk = refine(value, [want[n] for n in k_names])
    for what, x, y in (("parts", ca.values(), ck.values()), ("nets", na, nk)):
        x, y = collections.Counter(x), collections.Counter(y)
        if x != y:
            err.append("%s: %d differ" % (what, sum(((x - y) + (y - x)).values())))
    back = {c: n for c, n in zip(nk, k_names)}
    # Gates of MOSFETs in parallel are alike and may be exchanged. Everything else must be unique, or equal colours prove nothing
    twins = [n for c, n in zip(nk, k_names) if nk.count(c) > 1 and not n.startswith(".SW_G")]
    if twins:
        err.append("nets that cannot be told apart: %s" % twins)
    lost = [n for c, n in zip(nk, k_names) if c not in set(na)]
    if lost:
        err.append("nets not found in the Altium drawing: %d, for example %s" % (len(lost), lost[:12]))
        pa = collections.Counter(a_parts.values())
        pk = collections.Counter(value.values())
        err.append("values: %s" % {k: (pa[k], pk[k]) for k in set(pa) | set(pk) if pa[k] != pk[k]})
    print("Altium V7: %d sheets, %d parts, %d nets, compared with %d parts, %d nets of KiCad" % (len(cache), len(a_parts), len(single), len(value), len(want)))
    return err, back


# Resistors whose two ends are exchanged on the PCB of V6.1, without any effect on the circuit
TURNED = {"EGT_CIT_AMPILIFIER": ("R135", "R137", "R138", "R140", "R141", "R143")}

# Pads where the PCB of V6.1 really has another net than its schematic
DIFFERENT = {"EGT_CIT_AMPILIFIER": (("R140", "2"),), "ACS37800_CURRENT_SENS": (("R127", "2"), ("U8", "15"))}


def check_reader():
    """Leaf sheets of V6.1 without harness: every net of the drawing must be one net of the PCB, and the other way round within the sheet."""
    pads = {}
    for r in csv.DictReader(open(os.path.join(HW, "netlist", "components.csv"), newline="", encoding="utf-8")):
        leaf = r["sheet"].split("\\")[-1].replace("U_", "", 1)
        use = pads.setdefault(leaf, {}).setdefault(r["sheet"] + r["part"].split("#")[1], {})
        for p in r["pads"].split():
            if "=" in p:
                a, b = p.split("=", 1)
                use[r["part"].split("#")[0], a] = b
    err, compared, sheets = [], 0, 0
    for path in sorted(glob.glob(os.path.join(HW, "JetcuV6.1", "*.SchDoc"))):
        leaf = os.path.splitext(os.path.basename(path))[0]
        if leaf not in pads:
            continue
        s = Sheet(path)
        if s.symbols:
            continue
        ref = {i: r.get("_REF") for i, r in s.parts.items()}
        table = list(pads[leaf].values())[0]
        for r in TURNED.get(leaf, ()):
            table[r, "1"], table[r, "2"] = table[r, "2"], table[r, "1"]
        for q in DIFFERENT.get(leaf, ()):
            del table[q]
        sheets += 1
        for g in s.groups:
            pins = [(ref[it[1]], q) for it in g if it[0] == "pin" for q in s.pads.get(it[1:], [it[2]])]
            on = {table.get(q) for q in pins} - {None}
            compared += sum(1 for q in pins if q in table)
            if len(on) > 1:
                err.append("V6.1 %s: the reader joins %s" % (leaf, sorted(on)))
        first = {}
        for k, g in enumerate(s.groups):
            for q in {(ref[it[1]], q) for it in g if it[0] == "pin" for q in s.pads.get(it[1:], [it[2]])}:
                n = table.get(q)
                if n and n != "NC" and first.setdefault(n, k) != k and n.startswith("Net"):
                    err.append("V6.1 %s: the reader splits %s" % (leaf, n))
    print("Reader checked with V6.1: %d sheets, %d pins" % (sheets, compared))
    return err


def main():
    try:
        import olefile  # noqa: F401
    except ImportError:
        print("olefile not found, Altium files not checked")
        return 0
    err = check_reader() + check_v7()[0]
    for e in err:
        print("ERROR", e)
    print("%d problems" % len(err))
    return 1 if err else 0


if __name__ == "__main__":
    sys.exit(main())
