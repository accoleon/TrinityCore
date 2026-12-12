#!/usr/bin/env python3
"""Boss damage 0-50 s per spec (M), retail against ours, from the --json document of run T's windows.py (per-spec k/s per
player per 10 s window, ours the median of the pulls) times the spec's players and the window length.
usage: spec_0_50.py WINDOWS_JSON"""
import json, sys

doc = json.load(open(sys.argv[1]))
rn = doc["retail"]["nspec"]
on = next(iter(doc["ours"].values()))["nspec"]
rows = []
for spec, rec in doc["per_spec"].items():
    r = sum(w[0] for w in rec[:5]) * 10 * rn.get(spec, 0) / 1e3
    o = sum(w[1] for w in rec[:5]) * 10 * on.get(spec, 0) / 1e3
    rows.append((spec, rn.get(spec, 0), r, o))
rows.sort(key=lambda x: -(x[3] - x[2]))
print("boss damage 0-50 s per spec (M): retail | ours median pull | ours - retail")
for s, n, r, o in rows:
    print(f"{s:22} {n:2d} {r:6.2f} {o:6.2f} {o - r:+6.2f}")
print(f"total {sum(x[2] for x in rows):.2f} {sum(x[3] for x in rows):.2f} {sum(x[3] - x[2] for x in rows):+.2f}")
