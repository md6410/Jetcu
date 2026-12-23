"""Small helper that writes KiCad 7 schematics. Coordinates are in steps of 1.27 mm, y points down.

Every connection is also recorded as an intended net, so the netlist KiCad exports can be compared with it.
"""
import copy
import re
import uuid

U = 1.27
NS = uuid.UUID("7c1c8a52-5f5b-4f0e-9c39-6a6574637537")
LIBDIR = "/usr/share/kicad/symbols/%s.kicad_sym"
POWER = {"GND": "GND", "+3V3": "+3V3", "+5V": "+5V", "+12V": "+12V", "+3V3A": "+3.3VA"}


def uid(*a):
    return str(uuid.uuid5(NS, "/".join(str(x) for x in a)))


class Q(str):
    """A quoted string in an s-expression."""


def parse(t):
    st = [[]]
    for m in re.finditer(r'"((?:[^"\\]|\\.)*)"|([()])|([^\s()"]+)', t):
        if m[2] == "(":
            st.append([])
        elif m[2] == ")":
            x = st.pop()
            st[-1].append(x)
        elif m[3] is not None:
            st[-1].append(m[3])
        else:
            st[-1].append(Q(m[1]))
    return st[0][0]


def dump(x, ind=0):
    if not isinstance(x, list):
        return '"%s"' % x if isinstance(x, Q) else str(x)
    if all(not isinstance(a, list) for a in x):
        return "(" + " ".join(dump(a) for a in x) + ")"
    s, first = "(", True
    for a in x:
        if isinstance(a, list):
            s += "\n" + "  " * (ind + 1) + dump(a, ind + 1)
        else:
            s += ("" if first else " ") + dump(a)
        first = False
    return s + ")"


_cache = {}


def lib(name):
    if name not in _cache:
        with open(LIBDIR % name) as f:
            _cache[name] = {s[1]: s for s in parse(f.read()) if isinstance(s, list) and s[0] == "symbol"}
    return _cache[name]


def symbol(libname, n, new=None):
    """Symbol from the KiCad library, with 'extends' resolved and optionally renamed."""
    s = copy.deepcopy(lib(libname)[n])
    e = [a for a in s if isinstance(a, list) and a[0] == "extends"]
    if e:
        base = symbol(libname, e[0][1])
        pr = {a[1]: a for a in s if isinstance(a, list) and a[0] == "property"}
        out = ["symbol", Q(n)]
        for a in base[2:]:
            if isinstance(a, list) and a[0] == "property" and a[1] in pr:
                a = pr.pop(a[1])
            if isinstance(a, list) and a[0] == "symbol":
                a[1] = Q(a[1].replace(e[0][1], n, 1))
            out.append(a)
        s = out
    if new:
        for a in s:
            if isinstance(a, list) and a[0] == "symbol":
                a[1] = Q(a[1].replace(n, new, 1))
            if isinstance(a, list) and a[0] == "property" and a[1] == "Value":
                a[2] = Q(new)
        s[1] = Q(new)
    return s


def prop(s, name):
    for a in s:
        if isinstance(a, list) and a[0] == "property" and a[1] == name:
            return a
    return None


def pins(s):
    """[(unit, number, name, x, y, angle, type, hidden)], x and y in steps, y up."""
    r = []
    for u in s:
        if isinstance(u, list) and u[0] == "symbol":
            un, st = (int(v) for v in u[1].split("_")[-2:])
            if st > 1:
                continue
            for p in u:
                if isinstance(p, list) and p[0] == "pin":
                    d = {a[0]: a for a in p if isinstance(a, list)}
                    r.append((un, str(d["number"][1]), str(d["name"][1]), round(float(d["at"][1]) / U), round(float(d["at"][2]) / U),
                              int(float(d["at"][3])), p[1], "hide" in p))
    return r


def renumber(s, table):
    """Give pins new numbers. A pin that gets several numbers is repeated, the repeats hidden."""
    for u in s:
        if isinstance(u, list) and u[0] == "symbol":
            out = []
            for p in u:
                if isinstance(p, list) and p[0] == "pin":
                    old = [a for a in p if isinstance(a, list) and a[0] == "number"][0][1]
                    for i, n in enumerate(table[old]):
                        c = copy.deepcopy(p)
                        [a for a in c if isinstance(a, list) and a[0] == "number"][0][1] = Q(n)
                        if i:
                            c[1] = "passive"
                            c.append("hide")
                        out.append(c)
                else:
                    out.append(p)
            u[:] = out
    return s


def box(name, ref, footprint, units, width=20, desc=""):
    """Rectangular symbol. units: list of (left pins, right pins), pin = (number, name, type) or None for a gap.

    Several numbers on one pin are written '7,8'."""
    eff = lambda h=False: ["effects", ["font", ["size", "1.27", "1.27"]]] + (["hide"] if h else [])
    m = lambda v: "%g" % round(v * U, 4)
    top = max(len(l) if len(l) > len(r) else len(r) for l, r in units)
    s = ["symbol", Q(name), ["pin_names", ["offset", "1.016"]], ["in_bom", "yes"], ["on_board", "yes"]]
    s.append(["property", Q("Reference"), Q(ref), ["at", m(-width / 2), m(top + 3), "0"], ["effects", ["font", ["size", "1.27", "1.27"]], ["justify", "left"]]])
    s.append(["property", Q("Value"), Q(name), ["at", m(-width / 2), m(top + 1.4), "0"], ["effects", ["font", ["size", "1.27", "1.27"]], ["justify", "left"]]])
    s.append(["property", Q("Footprint"), Q(footprint), ["at", "0", "0", "0"], eff(True)])
    s.append(["property", Q("Datasheet"), Q("~"), ["at", "0", "0", "0"], eff(True)])
    if desc:
        s.append(["property", Q("ki_description"), Q(desc), ["at", "0", "0", "0"], eff(True)])
    for i, (left, right) in enumerate(units, 1):
        n = max(len(left), len(right))
        b = ["symbol", Q("%s_%d_1" % (name, i))]
        b.append(["rectangle", ["start", m(-width / 2), m(top)], ["end", m(width / 2), m(top - 2 * n)],
                  ["stroke", ["width", "0.254"], ["type", "default"]], ["fill", ["type", "background"]]])
        for side, lst in ((-1, left), (1, right)):
            for k, p in enumerate(lst):
                if not p:
                    continue
                for j, num in enumerate(p[0].split(",")):
                    pin = ["pin", p[2] if not j else "passive", "line", ["at", m(side * (width / 2 + 2)), m(top - 1 - 2 * k), "0" if side < 0 else "180"], ["length", "2.54"]]
                    if j:
                        pin.append("hide")
                    pin += [["name", Q(p[1]), eff()], ["number", Q(num), eff()]]
                    b.append(pin)
        s.append(b)
    return s


class Part:
    def __init__(self, sheet, sym, ref, value, x, y, rot, mirror, unit, fp, fields, text):
        self.__dict__.update(sheet=sheet, sym=sym, ref=ref, value=value, x=x, y=y, rot=rot, mirror=mirror, unit=unit, fp=fp, fields=fields, text=text)

    def pos(self, px, py):
        if self.mirror:
            px = -px
        a, b = {0: (px, -py), 90: (-py, -px), 180: (-px, py), 270: (py, px)}[self.rot]
        return self.x + a, self.y + b

    def pin(self, num):
        """Position and outward direction of a pin."""
        for un, n, _, px, py, ang, _, _ in self.sheet.proj.pins[self.sym]:
            if n == num and un in (0, self.unit):
                x, y = self.pos(px, py)
                dx, dy = {0: (-1, 0), 90: (0, -1), 180: (1, 0), 270: (0, 1)}[ang]
                x2, y2 = self.pos(px + dx, py + dy)
                return x, y, x2 - x, y2 - y
        raise KeyError((self.ref, self.sym, num))


class Sheet:
    def __init__(self, proj, name, title, n, paper="A3"):
        self.proj, self.name, self.title, self.n, self.paper = proj, name, title, n, paper
        self.parts, self.wires, self.labels, self.nc, self.texts = [], [], [], [], []
        self.flat = set()  # places where a supply is drawn as a label, because pins are close together
        self.count = {}
        self.connected = set()

    def add(self, sym, value, x, y, prefix=None, rot=0, mirror=False, unit=1, ref=None, fp=None, text=None, **fields):
        s = self.proj.sym[sym]
        if ref is None:
            prefix = prefix or prop(s, "Reference")[2]
            self.count[prefix] = self.count.get(prefix, 0) + 1
            ref = "%s%d%02d" % (prefix, self.n, self.count[prefix])
        assert (ref, unit) not in self.proj.refs and self.proj.kind.setdefault(ref, sym) == sym, "designator used twice: " + ref
        self.proj.refs.add((ref, unit))
        p = Part(self, sym, ref, value, x, y, rot, mirror, unit, fp or prop(s, "Footprint")[2], fields, text)
        self.parts.append(p)
        return p

    def intend(self, net, part, num):
        k = (part.ref, num)
        old = self.proj.intent.setdefault(k, net)
        assert old == net, "%s pin %s is meant for %s and %s" % (k + (old, net))
        self.connected.add((part.ref, part.unit, num))

    def net(self, part, table, stub=1):
        """Connect pins by a short wire with a label or power symbol. None marks a pin left open on purpose."""
        for num, net in table.items():
            x, y, dx, dy = part.pin(num)
            if net is None:
                self.nc.append((x, y))
                self.connected.add((part.ref, part.unit, num))
                self.proj.open.add((part.ref, num))
                continue
            self.intend(net, part, num)
            st = stub
            if net in POWER and dy == 0:
                if len(self.proj.pins[part.sym]) > 3:
                    self.flat.add((net, x + dx * stub, y))
                else:
                    st = max(stub, 3)
            self.wire((x, y), (x + dx * st, y + dy * st))
            self.tag(net, x + dx * st, y + dy * st, dx, dy)

    def join(self, net, *pts):
        """Record pins that are joined by drawn wires. pts: (part, pin)."""
        for part, num in pts:
            self.intend(net, part, num)

    def tag(self, net, x, y, dx=1, dy=0):
        if net[0] == ".":  # no name on the drawing
            return
        self.labels.append((net, x, y, dx, dy))

    def wire(self, *pts):
        for a, b in zip(pts, pts[1:]):
            if a != b:
                assert a[0] == b[0] or a[1] == b[1], ("diagonal wire", self.name, a, b)
                self.wires.append((a, b))

    def text(self, t, x, y, size=1.5):
        self.texts.append((t, x, y, size))

    # Two-pin parts ----------------------------------------------------------------------------------------------
    def v(self, sym, value, x, y, top=None, bottom=None, flip=False, **k):
        """Vertical two-pin part. Library symbols with horizontal pins (diodes) are turned; flip exchanges the ends."""
        horizontal = self.proj.pins[sym][0][4] == 0 and self.proj.pins[sym][0][3] != 0
        rot = (270 if horizontal else 0)
        if flip:
            rot = (rot + 180) % 360
        p = self.add(sym, value, x, y, rot=rot, **k)
        ends = sorted(("1", "2"), key=lambda n: p.pin(n)[1])
        self.net(p, {n: t for n, t in zip(ends, (top, bottom)) if t})
        p.top, p.bottom = ends
        return p

    def h(self, sym, value, x, y, left=None, right=None, flip=False, **k):
        horizontal = self.proj.pins[sym][0][4] == 0 and self.proj.pins[sym][0][3] != 0
        rot = 0 if horizontal else 90
        if flip:
            rot = (rot + 180) % 360
        p = self.add(sym, value, x, y, rot=rot, **k)
        ends = sorted(("1", "2"), key=lambda n: p.pin(n)[0])
        self.net(p, {n: t for n, t in zip(ends, (left, right)) if t})
        p.left, p.right = ends
        return p

    def bank(self, x, y, items, top, bottom="GND", step=9):
        """Row of capacitors between two rails. items: (symbol, value, footprint)."""
        for i, (sym, val, fp) in enumerate(items):
            p = self.v(sym, val, x + i * step, y, fp=fp)
            self.join(top, (p, p.top))
            self.join(bottom, (p, p.bottom))
        w = (len(items) - 1) * step
        if w:
            self.wire((x, y - 3), (x + w, y - 3))
            self.wire((x, y + 3), (x + w, y + 3))
        self.wire((x, y - 3), (x, y - 4))
        self.tag(top, x, y - 4, 0, -1)
        self.wire((x, y + 3), (x, y + 4))
        self.tag(bottom, x, y + 4, 0, 1)

    # Output -----------------------------------------------------------------------------------------------------
    def junctions(self):
        ends = {}
        for a, b in self.wires:
            for p in (a, b):
                ends[p] = ends.get(p, 0) + 1
        for p in self.parts:
            for un, n, _, _, _, _, _, hid in self.proj.pins[p.sym]:
                if un in (0, p.unit) and not hid:
                    q = p.pin(n)[:2]
                    ends[q] = ends.get(q, 0) + 1
        for q in ends:
            for a, b in self.wires:
                if q not in (a, b) and min(a[0], b[0]) <= q[0] <= max(a[0], b[0]) and min(a[1], b[1]) <= q[1] <= max(a[1], b[1]):
                    ends[q] += 2
        return [p for p, c in ends.items() if c > 2]

    def segments(self):
        """Wires cut at every connection, because KiCad only connects at wire ends."""
        cut = {p for w in self.wires for p in w} | {(l[1], l[2]) for l in self.labels}
        for p in self.parts:
            cut |= {p.pin(n)[:2] for un, n, *_ in self.proj.pins[p.sym] if un in (0, p.unit)}
        out = {}
        for a, b in self.wires:
            on = sorted(q for q in cut if min(a[0], b[0]) <= q[0] <= max(a[0], b[0]) and min(a[1], b[1]) <= q[1] <= max(a[1], b[1]))
            for v in zip(on, on[1:]):
                out[v] = 1
        return list(out)


class Project:
    def __init__(self, name):
        self.name, self.sym, self.pins, self.sheets, self.intent, self.open = name, {}, {}, [], {}, set()
        self.root = uid(name, "root")
        self.pwr = 0
        self.refs, self.kind = set(), {}

    def use(self, s, name=None):
        self.sym[s[1]] = s
        self.pins[s[1]] = pins(s)

    def sheet(self, *a, **k):
        s = Sheet(self, *a, n=len(self.sheets) + 1, **k)
        self.sheets.append(s)
        return s

    def save(self, folder, rev, date):
        where = {}
        for s in self.sheets:
            for l in s.labels:
                where.setdefault(l[0], set()).add(s.name)
        self.globals = {n for n, w in where.items() if len(w) > 1 and n not in POWER}
        libsym = ["kicad_symbol_lib", ["version", "20220914"], ["generator", "jetcu"]] + [self.sym[k] for k in sorted(self.sym)]
        with open("%s/jetcu.kicad_sym" % folder, "w") as f:
            f.write(dump(libsym) + "\n")
        for s in self.sheets:
            with open("%s/%s.kicad_sch" % (folder, s.name), "w") as f:
                f.write(dump(self.render(s, rev, date)) + "\n")

    def head(self, title, rev, date, paper, u):
        return ["kicad_sch", ["version", "20230121"], ["generator", "jetcu"], ["uuid", u], ["paper", Q(paper)],
                ["title_block", ["title", Q(title)], ["date", Q(date)], ["rev", Q(rev)], ["company", Q("Jetcu")],
                 ["comment", "1", Q("Not built, not tested. See docs/BOARD_V7_SCHEMATIC.md")]]]

    def render(self, s, rev, date):
        m = lambda v: "%g" % round(v * U, 4)
        o = self.head(s.title, rev, date, s.paper, uid(s.name))
        path = "/%s/%s" % (self.root, uid(s.name, "sheet"))
        body, used = [], set()

        def font(size=1.27, just=None, hide=False):
            e = ["effects", ["font", ["size", str(size), str(size)]]]
            if just:
                e.append(["justify", just] if isinstance(just, str) else ["justify"] + list(just))
            return e + (["hide"] if hide else [])

        def place(sym, ref, value, x, y, rot, mirror, unit, fp, fields, texts, key):
            used.add(sym)
            i = ["symbol", ["lib_id", Q("jetcu:" + sym)], ["at", m(x), m(y), str(rot)]]
            if mirror:
                i.append(["mirror", "y"])
            power = ref.startswith("#")
            i += [["unit", str(unit)], ["in_bom", "no" if power else "yes"], ["on_board", "yes"], ["dnp", "yes" if fields.get("dnp") else "no"], ["uuid", uid(s.name, key)]]
            i += texts
            i.append(["property", Q("Footprint"), Q(fp), ["at", m(x), m(y), "0"], font(hide=True)])
            i.append(["property", Q("Datasheet"), Q(fields.get("datasheet", "~")), ["at", m(x), m(y), "0"], font(hide=True)])
            for k, v in fields.items():
                if k not in ("dnp", "datasheet"):
                    i.append(["property", Q(k), Q(v), ["at", m(x), m(y), "0"], font(hide=True)])
            for un, n, *_ in self.pins[sym]:
                if un in (0, unit):
                    i.append(["pin", Q(n), ["uuid", uid(s.name, key, n)]])
            i.append(["instances", ["project", Q(self.name), ["path", Q(path), ["reference", Q(ref)], ["unit", str(unit)]]]])
            body.append(i)

        for a, b in s.segments():
            body.append(["wire", ["pts", ["xy", m(a[0]), m(a[1])], ["xy", m(b[0]), m(b[1])]], ["stroke", ["width", "0"], ["type", "default"]], ["uuid", uid(s.name, "w", a, b)]])
        for p in s.junctions():
            body.append(["junction", ["at", m(p[0]), m(p[1])], ["diameter", "0"], ["color", "0", "0", "0", "0"], ["uuid", uid(s.name, "j", p)]])
        for p in s.nc:
            body.append(["no_connect", ["at", m(p[0]), m(p[1])], ["uuid", uid(s.name, "nc", p)]])
        for i, (net, x, y, dx, dy) in enumerate(s.labels):
            flat = (net, x, y) in s.flat
            if net in POWER and not flat:
                self.pwr += 1
                down = net == "GND"
                rot = 180 if (dy < 0 and down) or (dy > 0 and not down) else 0
                sign = 1 if down != (rot == 180) else -1
                txt = [["property", Q("Reference"), Q("#PWR%03d" % self.pwr), ["at", m(x), m(y), "0"], font(hide=True)],
                       ["property", Q("Value"), Q(POWER[net]), ["at", m(x), m(y + sign * 2.8), "0"], font(1.0)]]
                place(POWER[net], "#PWR%03d" % self.pwr, POWER[net], x, y, rot, False, 1, "", {}, txt, "p%d" % i)
                continue
            ang = {(1, 0): 0, (-1, 0): 180, (0, -1): 90, (0, 1): 270}[(dx, dy)]
            just = "left" if ang in (0, 90) else "right"
            if net in self.globals or flat:
                body.append(["global_label", Q(POWER.get(net, net)), ["shape", "bidirectional"], ["at", m(x), m(y), str(ang)], font(just=just), ["uuid", uid(s.name, "l", i)],
                             ["property", Q("Intersheetrefs"), Q("${INTERSHEET_REFS}"), ["at", m(x), m(y), "0"], font(hide=True)]])
            else:
                body.append(["label", Q(net), ["at", m(x), m(y), str(ang)], font(just=(just, "bottom")), ["uuid", uid(s.name, "l", i)]])
        for i, (t, x, y, size) in enumerate(s.texts):
            body.append(["text", Q(t.replace("\n", "\\n")), ["at", m(x), m(y), "0"], font(size, ("left", "bottom")), ["uuid", uid(s.name, "t", i)]])
        for k, p in enumerate(s.parts):
            shown = self.pins[p.sym]
            two = len({q[1] for q in shown}) == 2
            horizontal = two and p.pin(shown[0][1])[1] == p.pin(shown[1][1])[1]
            rot = "90" if p.rot in (90, 270) else "0"
            if p.text:
                (rx, ry, rj), (vx, vy, vj) = p.text
            elif horizontal:
                d = 3.4 if p.sym == "FerriteBead" else 2.2
                (rx, ry, rj), (vx, vy, vj) = (0, -d, None), (0, d, None)
            elif two:
                (rx, ry, rj), (vx, vy, vj) = (1.9, -0.9, "left"), (1.9, 0.9, "left")
            elif p.sym.startswith("Q_") or len({q[1] for q in shown}) == 3:
                (rx, ry, rj), (vx, vy, vj) = (4, -1, "left"), (4, 1, "left")
            else:
                a, b = prop(self.sym[p.sym], "Reference")[3], prop(self.sym[p.sym], "Value")[3]
                f = lambda q: (float(q[1]) / U * (-1 if p.mirror else 1), -float(q[2]) / U, "left")
                (rx, ry, rj), (vx, vy, vj) = f(a), f(b)
            if rj and p.rot == 180 or rj and p.rot == 90 and two:
                rj = vj = {"left": "right", "right": "left"}[rj]
            if rj and p.mirror:
                rj = vj = {"left": "right", "right": "left"}[rj]
            txt = [["property", Q("Reference"), Q(p.ref), ["at", m(p.x + rx), m(p.y + ry), rot], font(just=rj, hide=p.ref.startswith("#"))],
                   ["property", Q("Value"), Q(p.value), ["at", m(p.x + vx), m(p.y + vy), rot], font(just=vj, hide=p.ref.startswith("#"))]]
            place(p.sym, p.ref, p.value, p.x, p.y, p.rot, p.mirror, p.unit, p.fp, p.fields, txt, "s%d" % k)
        ls = ["lib_symbols"]
        for n in sorted(used):
            c = copy.deepcopy(self.sym[n])
            c[1] = Q("jetcu:" + n)
            ls.append(c)
        o.append(ls)

        def down(x):
            """Leave room for the frame at the top."""
            for a in x:
                if isinstance(a, list):
                    if a and a[0] in ("at", "xy"):
                        a[2] = "%g" % round(float(a[2]) + 4 * U, 4)
                    else:
                        down(a)
        down(body)
        return o + body
