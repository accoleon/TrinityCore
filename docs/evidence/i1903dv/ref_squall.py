#!/usr/bin/env python3
"""Raging Squall and the tank's Frostspike line: ref_squall.py POS_DIR. Which moment's player positions the five impacts take."""
import sys, glob, os, math, statistics as st, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_geometry import Run, dist, C
near = collections.defaultdict(list); hitn = []; spread = []; ang = []
for f in sorted(glob.glob(sys.argv[1] + "/pos_*.json")):
    r = Run(f)
    for e in r.ev:
        if e["dt"] != "CastsE" or e["type"] != "cast" : continue
        t = r.t(e)
        if e.get("abilityGameID") == 1235623:
            hits = {x["targetID"] for x in r.ev if x["dt"] == "DamageTakenF" and x.get("abilityGameID") == 1235635 and abs(r.t(x) - t) < .3}
            for s in (-3, -2.5, -2, -1.5, -1, -.5):
                snap = {i: r.at((i, 0), t + s, .7) for i in r.players}; end = {i: r.at((i, 0), t, .7) for i in r.players}
                for i in r.players:
                    d = [dist(end[i], p) for p in snap.values() if p and end[i]]
                    if d: (near[(s, "hit" if i in hits else "missed")]).append(min(d))
            snap = [r.at((i, 0), t - 3, .7) for i in r.players]; snap = [p for p in snap if p]
            if len(snap) >= 4: spread.append(round(max(dist(a, b) for a in snap for b in snap), 1))
        if e.get("abilityGameID") == 1235783:
            b = r.at((r.boss[0], 0), t, 3)
            tank = collections.Counter(x["targetID"] for x in r.ev if x["dt"] == "DamageTakenF" and x.get("abilityGameID") == 1 and x.get("sourceID") == r.boss[0] and abs(r.t(x) - t) < 6).most_common(1)
            ks = [r.pos[k][0][1:3] for k in r.pos if k[0] in r.core and 0 <= r.pos[k][0][0] - t < 16]
            far = [p for p in ks if b and dist(p, b) > 5]
            p = tank and r.at((tank[0][0], 0), t, 1.5)
            if b and far and p:
                q = max(far, key=lambda p: dist(p, b))
                a = (math.degrees(math.atan2(q[1] - b[1], q[0] - b[0]) - math.atan2(p[1] - b[1], p[0] - b[0])) + 180) % 360 - 180
                ang.append((round(a), r.lvl, round(t)))
for k in sorted(near): v = sorted(near[k]); print("impact points = positions at %+.1f s: %s players n %d, nearest point median %.1f p10 %.1f p25 %.1f, inside 4 yd %.0f%%" % (k[0], k[1], len(v), st.median(v), v[len(v) // 10], v[len(v) // 4], 100 * sum(1 for x in v if x < 4) / len(v)))
print("party spread (largest pair distance) at the cast's begin:", sorted(spread), "median", st.median(spread))
print("angle from the tank (seen from the boss) to the farther core:", sorted(ang))
