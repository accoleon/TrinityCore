#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""Damage to the first Spirit of Hunger and to everything in seconds 0-15 and 15-30 from its first hit, each member of a log beside our bot of its spec.

spirit_damage.py MPLUS_COMPARE_DIR ARCHIVE
"""
import importlib.machinery
import importlib.util
import sys

SPIRIT = 245855
PAIRS = {"aa": 26019547, "ab": 26582959, "ac": 26968381, "ad": 26976463, "ae": 27177711, "af": 27217303, "ag": 27263458}
sys.path.insert(0, sys.argv[1])
loader = importlib.machinery.SourceFileLoader("mpc", sys.argv[1] + "/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader)
MC = importlib.util.module_from_spec(spec)
sys.modules["mpc"] = MC
loader.exec_module(MC)
cache = MC.WclCache("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
ours = {P.suffix: P for P in MC.Ours(sys.argv[2]).parties(None, None)}


def table(side):
    zero = min(h[0] for h in side["hits"] if h[4] == SPIRIT)
    out = {}
    for m, sp in side["members"].items():
        row = []
        for a, b in ((0, 15), (15, 30)):
            mine = [h for h in side["hits"] if h[1] == m and zero + a <= h[0] < zero + b]
            row.append((sum(h[3] for h in mine if h[4] == SPIRIT) / 1e6, sum(h[3] for h in mine) / 1e6,
                        sum(1 for c in side["casts"] if c[1] == m and zero + a <= c[0] < zero + b)))
        out[sp] = row
    return zero, out


for suffix, run in PAIRS.items():
    P = next((p for s, p in ours.items() if s.endswith(suffix)), None)
    log, us = (table(side) for side in (MC.align.ref_side(MC.resolve_ref(str(run), cache), 0, 215), MC.align.our_side(P, 0, 215)))
    print(f"## {suffix} {run}: first hit log {log[0]:.1f} s, ours {us[0]:.1f} s; on the Spirit M / on all M / casts, seconds 0-15 and 15-30")
    for sp, row in log[1].items():
        mine = us[1].get(sp, [(0, 0, 0)] * 2)
        print(f"  {sp:22s} log " + "  ".join("%5.1f /%6.1f /%3d" % x for x in row) + "   ours " + "  ".join("%5.1f /%6.1f /%3d" % x for x in mine))
    for title, t in (("log", log[1]), ("ours", us[1])):
        print(f"  {title:5s}together " + "  ".join("%5.1f /%6.1f" % (sum(r[i][0] for r in t.values()), sum(r[i][1] for r in t.values())) for i in (0, 1)))
