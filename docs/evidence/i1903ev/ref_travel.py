#!/usr/bin/env python3
"""Spoiled Supplies' throw in retail: the hit's delay after its wave against the member's distance to the boss; the Rotten Mushrooms (Toxic Spores
applications) per channel; the shortest time between two hits on one member. usage: ref_travel.py kills.json"""
import bisect, collections, json, math, statistics as st, sys
kills = json.load(open(sys.argv[1])); pts = []; gaps = []
for k in kills:
    boss = next((v for p, v in k["pos"].items() if k["npc"].get(p.split(".")[0]) == 241812), [])
    def at(v, t):
        i = bisect.bisect_left(v, [t]); c = [v[j] for j in (i - 1, i) if 0 <= j < len(v) and abs(v[j][0] - t) < 0.7]
        return min(c, key=lambda r: abs(r[0] - t)) if c else None
    casts = [e["t"] for e in k["ecasts"] if e["abilityGameID"] == 1234233 and e["type"] == "cast"]
    for c in casts:
        last = {}
        for h in k["taken"]:
            if h["abilityGameID"] != 1234734 or h["type"] != "damage" or not 0 < h["t"] - c < 9: continue
            d = h["t"] - c; wave = 1.1 if d < 3.3 else 3.3 if d < 5.5 else 5.5
            if h["targetID"] in last: gaps.append(d - last[h["targetID"]])
            last[h["targetID"]] = d
            a, b = at(boss, h["t"]), at(k["pos"].get(f"{h['targetID']}.0", []), h["t"])
            if a and b: pts.append((math.hypot(a[1] - b[1], a[2] - b[2]), d - wave))
by = collections.defaultdict(list)
for d, dt in pts: by[int(d // 5) * 5].append(dt)
for b, v in sorted(by.items()): print(f"{b:3d}-{b + 5} yd n {len(v):3d} delay median {st.median(v):.2f} s min {min(v):.2f} max {max(v):.2f}")
gaps.sort(); print("gap between two hits on one member: min %.2f p5 %.2f median %.2f n %d" % (gaps[0], gaps[len(gaps) // 20], st.median(gaps), len(gaps)))
