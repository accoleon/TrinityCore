#!/usr/bin/env python3
"""The rotation leg: per spec, damage per second and casts per minute per Den of Nalorakk run, base vs after.

usage: rotation_leg.py <base dir> <after dir>
Each dir holds `telemetry <slice> encounter <id> --json` files named <slice>-encounter-<id>.json. A run is one
instance (slice, instance_id); its boss kills are pooled by duration (dps = sum damage / sum duration, cpm
duration-weighted). Per spec: the mean of the runs per side, its run-to-run standard deviation, the pooled delta
over every kill, the casts-per-minute delta and Welch's t on the per-run dps.
"""
import json
import math
import statistics
import sys
from pathlib import Path


def runs(d):
    per_run = {}
    pooled = {}
    for path in sorted(Path(d).glob("*.json")):
        e = json.load(open(path))
        enc = e["encounter"]
        if enc["result"] != "kill":
            continue
        key = (path.name.split("-encounter-")[0], enc["instance_id"])
        dur = enc["duration_s"]
        for p in e["damage"]:
            for acc in (per_run.setdefault(key, {}).setdefault(p["spec"], [0, 0.0, 0.0]),
                        pooled.setdefault(p["spec"], [0, 0.0, 0.0])):
                acc[0] += p["amount"]
                acc[1] += dur
                acc[2] += p["cpm"] * dur / 60.0
    return per_run, pooled


def welch(a, b):
    va, vb = statistics.variance(a), statistics.variance(b)
    se = math.sqrt(va / len(a) + vb / len(b))
    return (statistics.mean(b) - statistics.mean(a)) / se if se else 0.0


base_runs, base_pool = runs(sys.argv[1])
after_runs, after_pool = runs(sys.argv[2])
print("side\trun\tspec\tdps\tcpm")
for side, rs in (("base", base_runs), ("after", after_runs)):
    for (slice_, inst), specs in sorted(rs.items()):
        for s, (a, t, c) in sorted(specs.items()):
            print(f"{side}\t{slice_}#{inst}\t{s}\t{a / t:.0f}\t{60 * c / t:.1f}")
print()
print(f"runs: base {len(base_runs)}, after {len(after_runs)}")
print("spec\tbase_dps_mean\tbase_sd_pct\tafter_dps_mean\tafter_sd_pct\tmean_delta_pct\tpooled_dps_delta_pct"
      "\tbase_cpm\tafter_cpm\tcpm_delta_pct\twelch_t")
for s in sorted(base_pool):
    if s not in after_pool:
        continue
    b = [sp[s][0] / sp[s][1] for sp in base_runs.values() if s in sp]
    a = [sp[s][0] / sp[s][1] for sp in after_runs.values() if s in sp]
    bp, ap = base_pool[s], after_pool[s]
    bcpm, acpm = 60 * bp[2] / bp[1], 60 * ap[2] / ap[1]
    bm, am = statistics.mean(b), statistics.mean(a)
    print(f"{s}\t{bm:.0f}\t{100 * statistics.stdev(b) / bm:.1f}\t{am:.0f}\t{100 * statistics.stdev(a) / am:.1f}"
          f"\t{100 * (am / bm - 1):+.1f}\t{100 * ((ap[0] / ap[1]) / (bp[0] / bp[1]) - 1):+.1f}"
          f"\t{bcpm:.1f}\t{acpm:.1f}\t{100 * (acpm / bcpm - 1):+.1f}\t{welch(b, a):+.2f}")
