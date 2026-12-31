"""Writes Altium schematic files (.SchDoc, binary version 5.0) without Altium. Units: 10 mil, y points up.

The records follow the files of board V6.1. A record is a line of |NAME=value pairs, a file is a list of records in an OLE container.
"""
import hashlib
import math
import struct

BLUE, DARK, RED, YELLOW, PALE = 16711680, 8388608, 128, 11599871, 8454143
FONTS = [(10, 0, 0), (16, 1, 0), (8, 0, 0)]


def ole(streams):
    """OLE compound file with the given streams in its root folder."""
    end, free, fatsect = 0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFD
    fat, body, mini, minifat, entries = [], [], b"", [], []

    def chain(data, first):
        n = (len(data) + 511) // 512
        body.append(data.ljust(n * 512, b"\0"))
        fat.extend([first + i + 1 for i in range(n - 1)] + [end])
        return first

    for name, data in streams:
        if len(data) < 4096:
            n, start = (len(data) + 63) // 64, len(minifat)
            minifat += [start + i + 1 for i in range(n - 1)] + [end]
            mini += data.ljust(n * 64, b"\0")
            entries.append((name, start, len(data)))
        else:
            entries.append((name, chain(data, len(fat)), len(data)))
    root = chain(mini, len(fat)) if mini else end
    mf = chain(struct.pack("<%dI" % len(minifat), *minifat).ljust((len(minifat) * 4 + 511) // 512 * 512, b"\xff"), len(fat)) if mini else end
    n_mf = (len(minifat) * 4 + 511) // 512

    def entry(name, kind, left, right, child, start, size):
        raw = name.encode("utf-16-le") + b"\0\0" if name else b""
        return raw.ljust(64, b"\0") + struct.pack("<HBBIII", len(raw), kind, 1, left, right, child) + bytes(16) + struct.pack("<IQQIQ", 0, 0, 0, start, size)

    # The folder is a sorted tree. Three names or fewer: the middle one on top.
    order = sorted(range(len(entries)), key=lambda i: (len(entries[i][0]), entries[i][0].upper()))
    assert 1 <= len(order) <= 3
    top = order[len(order) // 2]
    side = {i: (free, free) for i in order}
    side[top] = (order[0] + 1 if order[0] != top else free, order[-1] + 1 if order[-1] != top else free)
    d = entry("Root Entry", 5, free, free, top + 1, root, len(mini))
    for i, (name, start, size) in enumerate(entries):
        d += entry(name, 2, *side[i], free, start, size)
    d += (entry("", 0, free, free, free, 0, 0)) * (-len(d) // 128 % 4)
    folder = chain(d, len(fat))
    nfat = 1
    while nfat * 128 < len(fat) + nfat:
        nfat += 1
    assert nfat <= 109
    where = [len(fat) + i for i in range(nfat)]
    fat += [fatsect] * nfat
    fat += [free] * (nfat * 128 - len(fat))
    head = bytes.fromhex("d0cf11e0a1b11ae1") + bytes(16) + struct.pack("<HHHHH", 0x3E, 3, 0xFFFE, 9, 6) + bytes(6)
    head += struct.pack("<IIIIIIIII", 0, nfat, folder, 0, 4096, mf, n_mf, end, 0) + struct.pack("<109I", *(where + [free] * (109 - nfat)))
    return head + b"".join(body) + struct.pack("<%dI" % len(fat), *fat)


def pack(records):
    out = []
    for r in records:
        b = b""
        for k, v in r:
            v = str(v)
            if not v.isascii():                             # written twice, as Altium does
                b += ("|%%UTF8%%%s=%s||" % (k, v)).encode("utf-8")
            b += ("|%s=%s" % (k, v)).encode("cp1252")
        b += b"\0"
        out.append(struct.pack("<I", len(b)) + b)
    return b"".join(out)


def unique(*key):
    n = int.from_bytes(hashlib.sha256("/".join(str(k) for k in key).encode()).digest()[:8], "big")
    return "".join(chr(65 + n // 26 ** i % 26) for i in range(8))


def xy(name, v):
    """A coordinate, the part behind the point in 1/100000."""
    i = math.floor(v + 1e-9)
    f = round((v - i) * 100000)
    return ([(name, i)] if i else []) + ([(name + "_Frac", f)] if f > 0 else [])


def overbar(t):
    """KiCad ~{CS} is C\\S\\ in Altium."""
    while "~{" in t:
        a, b = t.split("~{", 1)
        w, b = b.split("}", 1)
        t = a + "".join(c + "\\" for c in w) + b
    return "" if t == "~" else t


class Doc:
    def __init__(self, name, width, height, title, number, total, rev, date):
        self.name, self.w, self.h, self.n = name, width, height, 0
        self.uid = unique(name)
        self.rec = [[("RECORD", 31), ("FontIdCount", len(FONTS))]]
        for i, (size, bold, italic) in enumerate(FONTS, 1):
            self.rec[0] += [("Size%d" % i, size)] + ([("Bold%d" % i, "T")] if bold else []) + [("FontName%d" % i, "Times New Roman")]
        self.rec[0] += [("UseMBCS", "T"), ("IsBOC", "T"), ("HotSpotGridOn", "T"), ("HotSpotGridSize", 4), ("SystemFont", 1), ("BorderOn", "T"), ("TitleBlockOn", "T"),
                        ("SheetNumberSpaceSize", 12), ("AreaColor", 16317695), ("SnapGridOn", "T"), ("SnapGridSize", 10), ("VisibleGridOn", "T"), ("VisibleGridSize", 10),
                        ("CustomX", width), ("CustomY", height), ("UseCustomSheet", "T"), ("CustomXZones", max(2, width // 300)), ("CustomYZones", max(2, height // 300)), ("CustomMarginWidth", 20), ("Display_Unit", 0)]
        for k, v in (("Title", title), ("SheetNumber", number), ("SheetTotal", total), ("Revision", rev), ("Date", date), ("DocumentName", name + ".SchDoc"), ("CompanyName", "Jetcu")):
            self.param(-1, k, v, hidden=True)

    def put(self, kind, *fields, owner=None, uid=True, index=True):
        r = [("RECORD", kind)]
        if owner is not None and owner >= 0:
            r.append(("OwnerIndex", owner))
        if index:
            self.n += 1
            r.append(("IndexInSheet", self.n))
        for f in fields:
            r += f if isinstance(f, list) else [f]
        if uid:
            r.append(("UniqueID", unique(self.name, len(self.rec))))
        self.rec.append(r)
        return len(self.rec) - 1

    def param(self, owner, name, text, x=0, y=0, hidden=False, just=0, font=1, kind=41):
        self.put(kind, ("OwnerPartId", -1), xy("Location.X", x), xy("Location.Y", y), [("Justification", just)] if just else [], ("Color", DARK), ("FontID", font),
                 [("IsHidden", "T")] if hidden else [], ("Text", text), ("Name", name), [("ReadOnlyState", 1)] if kind == 34 else [], owner=owner)

    def text(self, t, x, y, font=1, just=0, color=DARK):
        self.put(4, ("OwnerPartId", -1), xy("Location.X", x), xy("Location.Y", y), [("Justification", just)] if just else [], ("Color", color), ("FontID", font), ("Text", t))

    def wire(self, pts):
        f = [("LocationCount", len(pts))]
        for i, (x, y) in enumerate(pts, 1):
            f += [("X%d" % i, x), ("Y%d" % i, y)]
        self.put(27, ("OwnerPartId", -1), ("LineWidth", 1), ("Color", DARK), f)

    def junction(self, x, y):
        self.put(29, ("OwnerPartId", -1), ("Location.X", x), ("Location.Y", y), ("Color", RED))

    def label(self, net, x, y, vertical=False, left=False):
        """Net label. It has to sit on a wire; its lower left corner (or lower right, if left) is the hot spot."""
        self.put(25, ("OwnerPartId", -1), ("Location.X", x), ("Location.Y", y), [("Orientation", 1)] if vertical else [], [("Justification", 2)] if left else [], ("Color", RED), ("FontID", 1), ("Text", net))

    def power(self, net, x, y, direction):
        """direction: 0 right, 1 up, 2 left, 3 down."""
        self.put(17, ("OwnerPartId", -1), ("Style", 4 if net == "GND" else 2), [("ShowNetName", "T")] if net != "GND" else [], ("Location.X", x), ("Location.Y", y), ("Orientation", direction), ("Color", RED), ("FontID", 1), ("Text", net))

    def noerc(self, x, y):
        self.put(22, ("OwnerPartId", -1), ("Location.X", x), ("Location.Y", y), ("Color", 255), ("Symbol", "Thin Cross"), ("IsActive", "T"), ("SuppressAll", "T"))

    def port(self, name, x, y, width, io):
        """Connects at both ends: x and x + width."""
        self.put(18, ("OwnerPartId", -1), ("Style", 3), ("IOType", io), ("Alignment", 1), ("Width", width), ("Location.X", x), ("Location.Y", y), ("Color", RED), ("FontID", 1),
                 ("AreaColor", PALE), ("TextColor", RED), ("Name", name), ("Height", 10))

    def sheet(self, name, file, x, y, w, h, entries, color):
        """x, y: upper left corner. entries: (net, side 0 left 1 right, distance from the top, io type)"""
        o = self.put(15, ("OwnerPartId", -1), ("Location.X", x), ("Location.Y", y), ("XSize", w), ("YSize", h), ("Color", RED), ("AreaColor", color), ("IsSolid", "T"), ("SymbolType", "Normal"))
        for net, side, dist, io in entries:
            assert dist % 10 == 0
            self.put(16, ("OwnerPartId", -1), [("Side", side)] if side else [], ("DistanceFromTop", dist // 10), ("Color", RED), ("AreaColor", PALE), ("TextColor", RED), ("TextFontID", 1), ("TextStyle", "Full"),
                     ("Name", net), ("IOType", io), ("ArrowKind", "Block & Triangle"), owner=o)
        self.put(32, ("OwnerPartId", -1), ("Location.X", x), ("Location.Y", y + 2), ("Color", DARK), ("FontID", 2), ("Text", name), owner=o)
        self.put(33, ("OwnerPartId", -1), ("Location.X", x), ("Location.Y", y - h - 12), ("Color", DARK), ("FontID", 1), ("Text", file + ".SchDoc"), owner=o)

    def component(self, lib, desc, x, y, rot, part, parts, prims, pins, ref, value, params, footprint, padmap, uid):
        """prims, pins: per part number, in sheet coordinates. ref, value: (text, x, y, justification)"""
        o = self.put(1, ("LibReference", lib), ("ComponentDescription", desc), ("PartCount", parts + 1), ("DisplayModeCount", 1), ("OwnerPartId", -1), ("Location.X", x), ("Location.Y", y),
                     [("Orientation", rot // 90)] if rot else [], ("CurrentPartId", part), ("LibraryPath", "*"), ("SourceLibraryName", "*"), ("TargetFileName", "*"), ("AreaColor", YELLOW), ("Color", RED),
                     ("PartIDLocked", "T"), ("DesignItemId", lib), ("AllPinCount", sum(len(v) for v in pins.values())), ("UniqueID", unique(uid)), uid=False)
        for u, lst in sorted(prims.items()):
            for p in lst:
                own = [("IsNotAccesible", "T"), ("OwnerPartId", u)]
                if p[0] == "poly":
                    _, pts, fill, width = p
                    f = [("LocationCount", len(pts))]
                    for i, (a, b) in enumerate(pts, 1):
                        f += xy("X%d" % i, a) + xy("Y%d" % i, b)
                    if fill:
                        self.put(7, own, ("LineWidth", width), ("Color", BLUE), ("AreaColor", BLUE if fill == "outline" else YELLOW), ("IsSolid", "T"), f, owner=o)
                    else:
                        self.put(6, own, ("LineWidth", width), ("Color", BLUE), f, owner=o)
                elif p[0] == "rect":
                    _, (a, b), (c, d), fill, width = p
                    self.put(14, own, xy("Location.X", min(a, c)), xy("Location.Y", min(b, d)), xy("Corner.X", max(a, c)), xy("Corner.Y", max(b, d)), ("LineWidth", width), ("Color", RED),
                             ("AreaColor", BLUE if fill == "outline" else YELLOW), [("IsSolid", "T")] if fill else [], owner=o)
                elif p[0] == "arc":
                    _, (a, b), r, a0, a1, width = p
                    self.put(12, own, xy("Location.X", a), xy("Location.Y", b), xy("Radius", r), ("LineWidth", width), [("StartAngle", "%.3f" % a0)] if a0 else [], ("EndAngle", "%.3f" % a1), ("Color", BLUE), owner=o)
                elif p[0] == "text":
                    _, (a, b), t = p
                    self.put(4, own, xy("Location.X", a), xy("Location.Y", b), ("Justification", 4), ("Color", BLUE), ("FontID", 3), ("Text", t), owner=o)
        types = {"input": 0, "bidirectional": 1, "output": 2, "open_collector": 3, "passive": 4, "tri_state": 5, "power_in": 7, "power_out": 7, "no_connect": 4}
        for u, lst in sorted(pins.items()):
            for num, name, kind, tipx, tipy, direction, length, show_name, show_num in lst:
                # A pin is stored by the end at the body. direction: from the body to the tip
                dx, dy = ((1, 0), (0, 1), (-1, 0), (0, -1))[direction]
                self.put(2, ("OwnerPartId", u), ("FormalType", 1), ("Electrical", types[kind]), ("PinConglomerate", direction + 8 * show_name + 16 * show_num + 32), xy("PinLength", length),
                         xy("Location.X", tipx - dx * length), xy("Location.Y", tipy - dy * length), [("Name", overbar(name))] if overbar(name) else [], ("Designator", num), owner=o)
        self.param(o, "Designator", ref[0], *ref[1:3], just=ref[3], kind=34)
        self.param(o, "Comment", value[0], *value[1:3], just=value[3])
        for k, v in params.items():
            self.param(o, k, v, x, y, hidden=True)
        if footprint:
            m = self.put(44, owner=o, uid=False, index=False)
            m = self.put(45, ("ModelName", footprint), ("ModelType", "PCBLIB"), ("DatafileCount", 1), ("ModelDatafileEntity0", footprint), ("ModelDatafileKind0", "PCBLib"), ("IsCurrent", "T"), owner=m)
            i = self.put(46, owner=m, uid=False, index=False)
            for pin, lst in padmap.items():
                self.put(47, ("DesIntf", pin), ("DesImpCount", len(lst)), [("DesImp%d" % k, v) for k, v in enumerate(lst)], owner=i, uid=False)
            self.put(48, owner=m, uid=False, index=False)

    def save(self, path):
        head = "Protel for Windows - Schematic Capture Binary File Version 5.0"
        main = [[("HEADER", head), ("Weight", len(self.rec)), ("MinorVersion", 9), ("UniqueID", self.uid)]] + self.rec
        with open(path, "wb") as f:
            f.write(ole([("FileHeader", pack(main)), ("Storage", pack([[("HEADER", "Icon storage")]])), ("Additional", pack([[("HEADER", head)]]))]))
