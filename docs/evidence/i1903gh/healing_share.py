#!/usr/bin/env python3
"""healing_share.py JSON...: healing (absorbs besides) a member receives in the 10 s after a bellow, percent of its maximum health a second (ref_bellows / ours_bellows rows)."""
import json, statistics as st, sys, collections
for f in sys.argv[1:]:
    by = collections.defaultdict(list)
    for r in json.load(open(f)):
        if r.get("max") and r.get("before") and r.get("heal") and r["before"] > .9 * r["max"]: by[min(r["n"], 6)].append((r["heal"] / 10.5 / r["max"] * 100, r["absorbed"] / r["max"] * 100))
    print(f.split("/")[-1]); 
    for n in sorted(by):
        v = sorted(x[0] for x in by[n]); print(f"  bellow {n}: {len(v)} members met at over 90 percent, healed {st.median(v):.1f} percent a second (lowest quarter {v[len(v)//4]:.1f}), absorbed {st.median(x[1] for x in by[n]):.0f} percent")
