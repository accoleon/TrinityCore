#!/usr/bin/env python3
"""Damage per 1-s bin by the number of distinct targets the player damaged in that bin, reference vs ours.

Usage: bands.py OURS.json  (imports audit24's reference loader by running it as a module is avoided: re-reads the cache)
"""
import json, sys, runpy
from collections import defaultdict
sys.argv = ["audit24.py", "/tmp/a24/bands-scratch", sys.argv[1]]
import os; os.makedirs("/tmp/a24/bands-scratch", exist_ok=True)
import io, contextlib
with contextlib.redirect_stdout(io.StringIO()):
    g = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "audit24.py"))
ref, SPECS, datasets = g["ref"], g["SPECS"], g["datasets"]
BANDS = [(1, 1), (2, 3), (4, 6), (7, 10), (11, 99)]

def bins(players):
    b = defaultdict(lambda: [set(), 0])
    for i, p in enumerate(players):
        for d in p["damage"]:
            x = b[(i, int(d[0]))]
            x[0].add(d[5]); x[1] += d[2]
    return b

print("Damage per 1-s bin (bins where the player dealt damage), by distinct targets damaged in the bin")
print(f"{'spec':20} {'band':>6} | {'ref bins':>8} {'ref /bin':>9} {'ref /tgt':>9} | {'our bins':>8} {'ours /bin':>9} {'ours /tgt':>9} | {'ratio':>5}")
for spec in SPECS:
    rb = bins([ref[spec]]); ob = bins([p["players"][spec] for p in datasets[0][1]])
    for lo, hi in BANDS:
        r = [(len(v[0]), v[1]) for v in rb.values() if lo <= len(v[0]) <= hi]
        o = [(len(v[0]), v[1]) for v in ob.values() if lo <= len(v[0]) <= hi]
        rm = sum(x[1] for x in r) / len(r) if r else 0
        om = sum(x[1] for x in o) / len(o) if o else 0
        rt = sum(x[1] for x in r) / sum(x[0] for x in r) if r else 0
        ot = sum(x[1] for x in o) / sum(x[0] for x in o) if o else 0
        print(f"{spec:20} {f'{lo}-{hi}':>6} | {len(r):8} {g['fmt'](rm):>9} {g['fmt'](rt):>9} | {len(o):8} {g['fmt'](om):>9} {g['fmt'](ot):>9} | {(om/rm if rm else 0):5.2f}")
    print()
