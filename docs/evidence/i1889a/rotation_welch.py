#!/usr/bin/env python3
"""Per spec over Den runs: mean dps and cpm per side, the pooled cpm delta and Welch's t on per-run dps.

usage: rotation_welch.py <rotation_runs.py output tsv>
A run label is <side>-<copy>; the side is the part before the first '-'.
"""
import csv, math, statistics, sys
rows = {}
with open(sys.argv[1]) as fh:
    for line in fh:
        parts = line.rstrip("\n").split("\t")
        if len(parts) != 4 or parts[0] in ("run", "side"):
            continue
        try:
            dps, cpm = float(parts[2]), float(parts[3])
        except ValueError:
            continue
        side = parts[0].split("-")[0]
        rows.setdefault(parts[1], {}).setdefault(side, []).append((dps, cpm))
sides = sorted({s for v in rows.values() for s in v})
base, after = sides[0], sides[-1]
print("spec\tn_base\tn_after\tbase_dps\tafter_dps\tdps_delta_pct\tbase_sd_pct\tbase_cpm\tafter_cpm\tcpm_delta_pct\twelch_t")
for spec, v in sorted(rows.items()):
    b, a = v.get(base, []), v.get(after, [])
    if len(b) < 2 or len(a) < 2:
        continue
    bd, ad = [x[0] for x in b], [x[0] for x in a]
    bc, ac = statistics.mean(x[1] for x in b), statistics.mean(x[1] for x in a)
    mb, ma = statistics.mean(bd), statistics.mean(ad)
    vb, va = statistics.variance(bd), statistics.variance(ad)
    t = (ma - mb) / math.sqrt(vb / len(bd) + va / len(ad)) if vb + va > 0 else 0.0
    print(f"{spec}\t{len(b)}\t{len(a)}\t{mb:.0f}\t{ma:.0f}\t{100*(ma-mb)/mb:+.1f}\t{100*math.sqrt(vb)/mb:.0f}\t{bc:.1f}\t{ac:.1f}\t{100*(ac-bc)/bc:+.1f}\t{t:+.2f}")
