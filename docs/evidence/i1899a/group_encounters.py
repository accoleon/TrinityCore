#!/usr/bin/env python3
"""Copy each Den of Nalorakk encounter report (telemetry encounter --json) to <out>/<side>-<copy>-encounter-<id>.json, the
copy read from the party's bot-name suffix, and print rotation_runs.py arguments (<side>-<copy>=<json,...>).

usage: group_encounters.py <out dir> <side>=<dir of <id>.json> ...
"""
import glob, json, os, shutil, sys

BASE = ("Vorgufen", "Lumeth", "Penitra", "Flodim", "Brachorhou", "Kriadrar")
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
runs = {}
for arg in sys.argv[2:]:
    side, d = arg.split("=", 1)
    for p in sorted(glob.glob(f"{d}/*.json")):
        rep = json.load(open(p))
        if rep["encounter"].get("map") not in (2825, None):
            continue
        sufs = {r["player"][len(b):] for r in rep["damage"] for b in BASE if r["player"].startswith(b)}
        if len(sufs) != 1:
            continue
        suf = sufs.pop() or "-"
        dst = f"{out}/{side}-{suf}-encounter-{os.path.basename(p)}"
        shutil.copy(p, dst)
        runs.setdefault(f"{side}-{suf}", []).append(dst)
print(" ".join(f"{k}={','.join(v)}" for k, v in sorted(runs.items())))
print({k: len(v) for k, v in runs.items()}, file=sys.stderr)
