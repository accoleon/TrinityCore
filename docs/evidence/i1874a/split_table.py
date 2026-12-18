#!/usr/bin/env python3
"""Before/after table from botperf_summary.py outputs: per timer, per side the mean over slices of calls/min, mean_us
and core_pct, and the after/base change of mean_us and core_pct.

usage: split_table.py <timer_regex> base=<tsv>[,tsv...] after=<tsv>[,tsv...]
"""
import re, statistics, sys

pat = re.compile(sys.argv[1])
sides = {}
for arg in sys.argv[2:]:
    side, paths = arg.split("=", 1)
    for path in paths.split(","):
        for line in open(path):
            f = line.rstrip("\n").split("\t")
            if len(f) < 11 or not pat.fullmatch(f[0]):
                continue
            sides.setdefault(side, {}).setdefault(f[0], []).append((float(f[2]), float(f[4]), float(f[10])))
base, after = sides["base"], sides["after"]
print("timer\tbase_calls_min\tafter_calls_min\tbase_mean_us\tafter_mean_us\tmean_change\tbase_core_pct\tafter_core_pct\tcore_change")
rows = []
for t in base:
    if t not in after:
        continue
    b = [statistics.mean(x[i] for x in base[t]) for i in range(3)]
    a = [statistics.mean(x[i] for x in after[t]) for i in range(3)]
    ch = lambda x, y: f"{(y / x - 1) * 100:+.1f}%" if x else "-"
    rows.append((b[2], f"{t}\t{b[0]:.0f}\t{a[0]:.0f}\t{b[1]:.2f}\t{a[1]:.2f}\t{ch(b[1], a[1])}\t{b[2]:.3f}\t{a[2]:.3f}\t{ch(b[2], a[2])}"))
for _, r in sorted(rows, reverse=True):
    print(r)
