#!/usr/bin/env python3
"""Per BotPerf timer, base arm vs after arm (botperf_summary.py outputs): calls/min, mean us, delta, core %.

usage: compare_arms.py <base tsv> <after tsv>
"""
import sys


def load(path):
    rows = {}
    for line in open(path).read().split("\n")[2:]:
        p = line.split("\t")
        if len(p) >= 11:
            rows[p[0]] = (float(p[2]), float(p[4]), float(p[10]))
    return rows


b, a = load(sys.argv[1]), load(sys.argv[2])
print("timer\tcalls_per_min base\tafter\tmean_us base\tafter\tmean delta %\tcore_pct base\tafter")
for core, t in sorted(((b[t][2], t) for t in b if t in a), reverse=True):
    (bc, bm, bp), (ac, am, ap) = b[t], a[t]
    print(f"{t}\t{bc:.0f}\t{ac:.0f}\t{bm:.2f}\t{am:.2f}\t{(am / bm - 1) * 100 if bm else 0:+.1f}\t{bp:.3f}\t{ap:.3f}")
