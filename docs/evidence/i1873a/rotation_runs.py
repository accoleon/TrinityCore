#!/usr/bin/env python3
"""Per run (one Den party's three boss kills) and spec: dps and casts per minute pooled by duration.

usage: rotation_runs.py <label>=<json,json,json> ...
Matches players to a run by the bot name's suffix-free spec; prints one row per run and spec, then per spec the
median, minimum and maximum over the runs of each label.
"""
import json, statistics, sys

runs = {}
for arg in sys.argv[1:]:
    label, paths = arg.split("=", 1)
    per = {}
    for path in paths.split(","):
        d = json.load(open(path))
        dur = d["encounter"]["duration_s"]
        for p in d["damage"]:
            acc = per.setdefault(p["spec"], [0, 0.0, 0.0])
            acc[0] += p["amount"]
            acc[1] += dur
            acc[2] += p["cpm"] * dur / 60.0
    runs[label] = {s: (a / t, 60 * c / t) for s, (a, t, c) in per.items()}
print("run\tspec\tdps\tcpm")
for label, specs in runs.items():
    for s, (dps, cpm) in sorted(specs.items()):
        print(f"{label}\t{s}\t{dps:.0f}\t{cpm:.1f}")
print("side\tspec\tdps_median\tdps_min\tdps_max\tcpm_median\tcpm_min\tcpm_max")
sides = {}
for label, specs in runs.items():
    for s, v in specs.items():
        sides.setdefault((label.split("-")[0], s), []).append(v)
for (side, s), vs in sorted(sides.items(), key=lambda kv: (kv[0][1], kv[0][0])):
    d = [v[0] for v in vs]
    c = [v[1] for v in vs]
    print(f"{side}\t{s}\t{statistics.median(d):.0f}\t{min(d):.0f}\t{max(d):.0f}\t{statistics.median(c):.1f}\t{min(c):.1f}\t{max(c):.1f}")
