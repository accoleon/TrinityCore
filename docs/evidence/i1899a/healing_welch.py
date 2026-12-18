#!/usr/bin/env python3
"""Per healer spec over Den runs: healing per second (the encounter report's healing table, pooled by duration over a run's
three kills) per side, and Welch's t on the per-run values.

usage: healing_welch.py <label>=<json,json,json> ...      (the arguments group_encounters.py prints)
A label is <side>-<copy>; the side is the part before the first '-'. Only players whose role is healer count.
"""
import json, math, statistics, sys

per_side = {}
print("run\tspec\thps")
for arg in sys.argv[1:]:
    label, paths = arg.split("=", 1)
    acc = {}
    for path in paths.split(","):
        d = json.load(open(path))
        dur = d["encounter"]["duration_s"]
        for p in d["healing"]:
            if p["role"] != "healer":
                continue
            a = acc.setdefault(p["spec"], [0, 0.0])
            a[0] += p["amount"]
            a[1] += dur
    for spec, (amount, secs) in sorted(acc.items()):
        print(f"{label}\t{spec}\t{amount / secs:.0f}")
        per_side.setdefault(spec, {}).setdefault(label.split("-")[0], []).append(amount / secs)
print("spec\tn_base\tn_after\tbase_hps\tafter_hps\thps_delta_pct\twelch_t")
for spec, sides in sorted(per_side.items()):
    names = sorted(sides)
    b, a = sides[names[0]], sides[names[-1]]
    if len(b) < 2 or len(a) < 2:
        continue
    mb, ma, vb, va = statistics.mean(b), statistics.mean(a), statistics.variance(b), statistics.variance(a)
    t = (ma - mb) / math.sqrt(vb / len(b) + va / len(a)) if vb + va > 0 else 0.0
    print(f"{spec}\t{len(b)}\t{len(a)}\t{mb:.0f}\t{ma:.0f}\t{100 * (ma - mb) / mb:+.1f}\t{t:+.2f}")
