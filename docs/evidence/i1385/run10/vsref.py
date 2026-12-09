#!/usr/bin/env python3
"""Per-player spec and vs_ref (damage, healers by healing) across encounter report JSONs.

usage: vsref.py <label>=<encounter.json> ...
"""
import json
import sys

cols = []
rows = {}
for arg in sys.argv[1:]:
    label, path = arg.split("=", 1)
    r = json.load(open(path))
    e = r["encounter"]
    cols.append(f"{label} {e['duration_s']:.0f}s")
    heal = {h["player"]: h for h in r["healing"]}
    for d in r["damage"]:
        src = heal.get(d["player"]) if d["role"] == "healer" else d
        v = src.get("vs_ref") if src else None
        rows.setdefault(d["player"], {})[len(cols) - 1] = (d["spec"], v)
print(f"{'player':9} " + " ".join(f"{c:>34}" for c in cols))
for p in sorted(rows):
    cells = []
    for i in range(len(cols)):
        spec, v = rows[p].get(i, ("-", None))
        cells.append(f"{spec[:24]:>24} {('%.2f' % v) if v is not None else '-':>9}")
    print(f"{p:9} " + " ".join(cells))
