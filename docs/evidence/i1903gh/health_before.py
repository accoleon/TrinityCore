#!/usr/bin/env python3
"""health_before.py LABEL:JSON ...: median health just before each bellow and the lowest in the 10 s after, percent of maximum (ref_bellows / ours_bellows rows). Ours: the health logged at the hit plus what the hit removed."""
import collections, json, statistics as st, sys
for a in sys.argv[1:]:
    label, f = a.split(":"); b = collections.defaultdict(list); low = collections.defaultdict(list)
    for r in json.load(open(f)):
        before = r["before"] if "before" in r else (r["hp_after"] + r["removed_hit"] if r.get("hp_after") is not None else None)
        if not before or not r.get("max") or r["n"] > 7: continue
        b[r["n"]].append(min(100, before / r["max"] * 100)); low[r["n"]].append(max(0, r["low"] or 0) / r["max"] * 100)
    print(f"{label:22}" + "  ".join(f"b{n} {st.median(b[n]):.0f}/{st.median(low[n]):.0f} ({len(b[n])})" for n in sorted(b)))
