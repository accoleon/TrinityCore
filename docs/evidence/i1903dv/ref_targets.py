#!/usr/bin/env python3
"""When the Shattering Frostspike and Raging Squall points are chosen, and the Snowdrift reach: ref_targets.py POS_DIR WCL_DIR"""
import sys, glob, os, json, collections, statistics as st
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_geometry import Run, dist, C
off = collections.defaultdict(list); sd_in = []; sd_lag = []
print("types:", {a: dict(collections.Counter(e["type"] for f in glob.glob(sys.argv[2] + "/*_*.json") for e in json.load(open(f))["kills"][0]["events"] if e["ability"] == a)) for a in (1235635, 1235795, 1235641, 1263590, 1263597, 1234314)})
for f in sorted(glob.glob(sys.argv[1] + "/pos_*.json")):
    r = Run(f); done = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1235783 and e["type"] == "cast" and e["dt"] == "CastsE"]
    who = []
    for k in [k for k in r.pos if k[0] in r.core]:
        v = r.pos[k]; p = v[0][1:3]; d = [x for x in done if 0 <= v[0][0] - x < 16]
        if not d: continue
        d = d[-1]
        for s in (-3.0, -2.5, -2.0, -1.5, -1.0, -.5, 0.0, .5):
            q = sorted((dist(w, p), r.n(i)[:7]) for i in r.players for w in [r.at((i, 0), d + s, .8)] if w)
            if q: off[s].append(q[0][0]); 
            if s == -3.0 and q: who.append("%s %.1f" % (q[0][1], q[0][0]))
    print("+%d nearest player at the cast's begin to each core:" % r.lvl, who)
    # Snowdrift reach: aura on/off distance from the nearest live core corpse
    dr = [(r.t(e), r.pos[(e["sourceID"], e.get("sourceInstance", 0))][-1][1:3]) for e in r.ev if e.get("abilityGameID") == 1234314 and e["type"] == "cast" and e["dt"] == "CastsE" and r.pos.get((e["sourceID"], e.get("sourceInstance", 0)))]
    for e in r.ev:
        if e["dt"] == "DebuffsF" and e.get("abilityGameID") == 1235841 and e["type"] == "applydebuff":
            p = r.at((e["targetID"], 0), r.t(e), .3)
            c = [dist(p, q) for t, q in dr if p and t + .5 < r.t(e) < t + 60]
            if c: sd_in.append(round(min(c), 1))
for s in sorted(off): print("offset %+.1f s from the cast's end: nearest player to the core median %.1f p25 %.1f p75 %.1f n %d, within 1 yd %d" % (s, st.median(off[s]), sorted(off[s])[len(off[s]) // 4], sorted(off[s])[3 * len(off[s]) // 4], len(off[s]), sum(1 for x in off[s] if x < 1)))
print("Snowdrift entered at yd from its core:", sorted(sd_in))
