#!/usr/bin/env python3
"""Per-spec damage per second and casts per minute over a set of encounter reports (telemetry encounter --json),
pooled by duration, for two sides.

usage: rotation_compare.py <base json,...> <after json,...>
Per encounter and pooled: dps (sum amount / sum duration) and cpm (duration-weighted), after vs base in percent.
"""
import json, sys


def load(paths):
    per = {}
    rows = []
    for path in paths.split(","):
        d = json.load(open(path))
        dur = d["encounter"]["duration_s"]
        name = d["encounter"]["name"]
        for p in d["damage"]:
            key = p["spec"]
            acc = per.setdefault(key, {"amount": 0, "dur": 0.0, "casts": 0.0})
            acc["amount"] += p["amount"]
            acc["dur"] += dur
            acc["casts"] += p["cpm"] * dur / 60.0
            rows.append((name, key, p["amount"] / dur, p["cpm"]))
    return per, rows


base, base_rows = load(sys.argv[1])
after, after_rows = load(sys.argv[2])
print("encounter\tspec\tbase_dps\tafter_dps\tdps_delta_pct\tbase_cpm\tafter_cpm\tcpm_delta_pct")
amap = {(n, s): (dps, cpm) for n, s, dps, cpm in after_rows}
for n, s, dps, cpm in base_rows:
    if (n, s) in amap:
        adps, acpm = amap[(n, s)]
        print(f"{n}\t{s}\t{dps:.0f}\t{adps:.0f}\t{100 * (adps - dps) / dps:+.1f}\t{cpm:.1f}\t{acpm:.1f}\t{100 * (acpm - cpm) / cpm:+.1f}")
print("POOLED\tspec\tbase_dps\tafter_dps\tdps_delta_pct\tbase_cpm\tafter_cpm\tcpm_delta_pct")
for s, b in base.items():
    a = after.get(s)
    if not a:
        continue
    bd, ad = b["amount"] / b["dur"], a["amount"] / a["dur"]
    bc, ac = 60 * b["casts"] / b["dur"], 60 * a["casts"] / a["dur"]
    print(f"all\t{s}\t{bd:.0f}\t{ad:.0f}\t{100 * (ad - bd) / bd:+.1f}\t{bc:.1f}\t{ac:.1f}\t{100 * (ac - bc) / bc:+.1f}")
