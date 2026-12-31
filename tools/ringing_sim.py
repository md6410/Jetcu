#!/usr/bin/env python3
"""Ringing at the half bridges, in ngspice: python3 tools/ringing_sim.py

One high side pulse into an inductive load. The MOSFETs are fitted by hand to typical charges and
capacitances, NOT manufacturer models, and the wiring inductance is assumed. So compare the cases, and
measure the real peaks on the board.
IPF067N20NM6: threshold, transconductance, gate resistance, Ciss, Crss, Qoss and Qrr from the datasheet Rev. 2.1, and
the driver resistances from that of the UCC21540. The Toshiba parts are from product pages and estimates.
"""
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

# vt, kp, rds, rg, cgs, cgd at 0 V / high voltage, output capacitance at 0 V, storage time of the diode
FET = {
    "IPF067N20NM6": dict(vt=3.7, kp=22, r=6.2e-3, rg=2.8, cgs=5.6e-9, gmax=2.0e-9, gmin=29e-12, cjo=13.9e-9, tt=19e-9, bv=200),
    "TPH1R306PL": dict(vt=2.0, kp=300, r=1.1e-3, rg=0.7, cgs=6.1e-9, gmax=2.5e-9, gmin=80e-12, cjo=9.3e-9, tt=3e-9, bv=60),
    "TPHR8504PL": dict(vt=1.9, kp=300, r=0.8e-3, rg=0.8, cgs=7.2e-9, gmax=3.0e-9, gmin=120e-12, cjo=11.0e-9, tt=3e-9, bv=40),
}


def run(fet, vbus, amps, ron, roff, drv_on, drv_off, vdrv, loop, lcs=0.0, cgs_ext=0.0, dead=400e-9, snub=None, lsup=20e-9, ceramic=20e-6, bulk_esl=None, lshunt=0.0, recovery=True, rac=0.03):
    f = dict(FET[fet])
    if not recovery:
        f["tt"] = 0
    f["bv"] = 1000           # no avalanche: shows what the ringing would reach
    t0, w = 0.5e-6, 3e-6
    lhalf = (loop - lshunt) / 2 - lcs
    L = 200e-6
    s = ["* half bridge", ".model M VDMOS(Vto=%g Kp=%g Rd=%g Rs=%g Rg=%g Cgs=%g Cgdmax=%g Cgdmin=%g A=0.5 Cjo=%g M=0.5 VJ=0.8 Is=1e-10 Rb=1m TT=%g BV=%g Lambda=0.001)"
         % (f["vt"], f["kp"], f["r"] * .7, f["r"] * .3, f["rg"], f["cgs"], f["gmax"], f["gmin"], f["cjo"], f["tt"], f["bv"] * 1.1),
         ".model DS D(Is=1e-6 Rs=0.15 N=1.05 Cjo=100p)",
         "Vb src 0 %g" % vbus, "Ls src vb1 %g" % lsup, "Rs1 vb1 vb 5m"]
    if ceramic:
        s += ["Cc vb cc %g ic=%g" % (ceramic, vbus), "Rcc cc 0 3m"]
    s += ["Lh vb vbx %g" % lhalf, "Rac vbx dh %g" % rac,
          "M1 dh gh sh M", "Lch sh sw %g" % max(lcs, 1e-12), "Lm sw dl %g" % (lhalf / 2),
          "M2 dl gl sl M", "Lcl sl s2 %g" % max(lcs, 1e-12), "Lsh s2 s3 %g" % (lhalf / 2 + lshunt), "Rsh s3 0 10m",
          "Il sw 0 %g" % amps]
    if snub:
        s += ["Rsn dl sn %g" % snub[0], "Csn sn 0 %g ic=0" % snub[1]]
    # drivers: edge 15 ns, own resistance different for on and off; reference is the source behind the common inductance
    edge = 15e-9
    a, b, c = t0, t0 + w, t0 + w + dead
    s += ["Vh ch 0 PWL(0 0 %g 0 %g 1 %g 1 %g 0)" % (a, a + edge, b, b + edge),
          "Vl cl 0 PWL(0 1 %g 1 %g 0 %g 0 %g 1)" % (a - dead, a - dead + edge, c, c + edge)]
    for n, ref, ctl in (("h", "sw", "ch"), ("l", "s2", "cl")):
        s += ["Bd%s do%s %s V=%g*V(%s)" % (n, n, ref, vdrv, ctl),
              "Bo%s do%s dr%s I=(V(do%s)-V(dr%s))/(V(%s)>0.5?%g:%g)" % (n, n, n, n, n, ctl, drv_on, drv_off),
              "Rg%s dr%s g%s %g" % (n, n, n, ron), "Lg%s dr%s dq%s 1p" % (n, n, n)]
        if roff is not None:
            s += ["Rf%s g%s gd%s %g" % (n, n, n, roff), "Df%s gd%s dq%s DS" % (n, n, n)]
        if cgs_ext:
            s += ["Ce%s g%s %s %g" % (n, n, ref, cgs_ext)]
    folder = tempfile.TemporaryDirectory()
    out = os.path.join(folder.name, "out")
    s += [".options method=gear reltol=0.002 abstol=1n vntol=10u gmin=1e-9 rshunt=1e9", ".tran 0.2n 5.2u 0 0.4n",
          ".control", "run", "wrdata %s v(dh,sh) v(dl,sl) v(gl,sl) v(gh,sh) v(sw) v(vb) i(Lh)" % out, "quit", ".endc", ".end"]
    p = os.path.join(folder.name, "in.cir")
    open(p, "w").write("\n".join(s))
    r = subprocess.run(["ngspice", "-b", p], capture_output=True, text=True)
    try:
        rows = [[float(x) for x in l.split()] for l in open(out + ".data" if os.path.exists(out + ".data") else out)]
    except OSError:
        sys.exit(r.stdout[-3000:] + r.stderr[-3000:])
    T = [x[0] for x in rows]
    col = lambda k: [x[2 * k + 1] for x in rows]
    vh, vl, gl, gh, sw, vb, il = (col(k) for k in range(7))
    on = [i for i, t in enumerate(T) if t0 <= t < t0 + 1.5e-6]
    off = [i for i, t in enumerate(T) if t0 + w <= t < t0 + w + 1.5e-6]
    if not T or T[-1] < 5.1e-6:
        return dict(err="stopped at %g" % (T[-1] if T else 0))
    res = dict(low=max(vl[i] for i in on), high=max(vh[i] for i in off), under=min(sw[i] for i in off), bus=max(vb[i] for i in off))
    pk = [i for i in on if 0 < i < len(T) - 1 and vl[i] > vl[i - 1] and vl[i] >= vl[i + 1] and vl[i] > vbus * 1.005 and T[i] > T[max(on, key=lambda k: vl[k])] - 1e-9]
    res["mhz"] = 1e-6 / (T[pk[1]] - T[pk[0]]) if len(pk) > 1 else 0
    # low side gate while the switching node rises; and after the high side command goes, how long its gate stays above the threshold
    top = [i for i in on if gl[i] > -99]
    res["miller"] = max(gl[i] for i in top)
    # time from the driver's command until the high side gate is below the threshold
    x = [T[i] for i in range(len(T)) if T[i] > b and gh[i] < f["vt"] * 0.8]
    res["toff"] = (x[0] - b) * 1e9 if x else 9999
    # slope 20..80 %
    res["eon"] = sum((T[i] - T[i-1]) * vh[i] * il[i] for i in on if i and T[i] < t0 + 0.3e-6) * 1e6
    res["eoff"] = sum((T[i] - T[i-1]) * vh[i] * il[i] for i in off if T[i] < t0 + w + 0.3e-6) * 1e6
    lo = [T[i] for i in on if vl[i] > .2 * vbus]; hi = [T[i] for i in on if vl[i] > .8 * vbus]
    res["dvdt"] = .6 * vbus / max(hi[0] - lo[0], 1e-12) * 1e-9 if hi else 0
    return res


CONVERTER = dict(fet="IPF067N20NM6", amps=26, ron=3.3, roff=1, drv_on=1.5, drv_off=0.55, vdrv=12, dead=200e-9, loop=10e-9)
STARTER = dict(fet="IPF067N20NM6", amps=57, vbus=28, ron=10, roff=2.2, drv_on=8, drv_off=6.7, vdrv=12, loop=20e-9, lshunt=1e-9)
PUMP = dict(fet="TPH1R306PL", amps=20, vbus=28, ron=5.1, roff=1, drv_on=8, drv_off=6.7, vdrv=12, loop=15e-9, lshunt=2e-9)
V61 = dict(fet="TPHR8504PL", amps=10, ron=16, roff=None, drv_on=8, drv_off=6.7, vdrv=10, loop=30e-9, lshunt=5e-9, dead=900e-9)
BARE = dict(V61, loop=60e-9, ceramic=None, lsup=100e-9, cgs_ext=2e-9)


def cases():
    for v in (80, 100):
        for ron in (3.3, 10, 15, 22):
            for snub in (None, (4.7, 2.2e-9)):
                yield "V7 converter %d V, Ron %g%s" % (v, ron, ", 4.7 ohm + 2.2 nF" if snub else ""), dict(CONVERTER, vbus=v, ron=ron, snub=snub)
    yield "V7 starter 28 V 57 A", STARTER
    yield "V7 pump 28 V 20 A, as drawn", PUMP
    yield "V7 pump, Ron 33", dict(PUMP, ron=33)
    yield "V7 pump, Ron 33, 2.2 ohm + 4.7 nF", dict(PUMP, ron=33, snub=(2.2, 4.7e-9))
    for v in (18, 28):
        yield "V6.1 pump %d V 10 A, as built" % v, dict(BARE, vbus=v)
        yield "V6.1 pump %d V, capacitors, no 2 nF" % v, dict(V61, vbus=v)
        yield "V6.1 pump %d V, the same with TPH1R306PL" % v, dict(V61, vbus=v, fet="TPH1R306PL")


def both(case):
    return case[0], run(recovery=False, **case[1]), run(recovery=True, **case[1])


if __name__ == "__main__":
    print("%-46s %-11s %-11s %5s %6s %6s %6s" % ("Lowest and highest estimate", "low side V", "high side V", "MHz", "Eon uJ", "Eoff", "off ns"))
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for name, a, b in pool.map(both, cases()):
            if "err" in a or "err" in b:
                sys.exit("%s: %s" % (name, a.get("err") or b.get("err")))
            print("%-46s %4.0f - %-4.0f %4.0f - %-4.0f %5.0f %6.0f %6.0f %6.0f" % (name, a["low"], b["low"], a["high"], b["high"], a["mhz"], a["eon"], a["eoff"], a["toff"]))
