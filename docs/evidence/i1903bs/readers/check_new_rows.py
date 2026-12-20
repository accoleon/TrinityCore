#!/usr/bin/env python3
"""i1903bs readers over a slice telemetry copy and extract_ours.py's parties json (key start to first wipe).

Usage: check_new_rows.py DB PARTIES.json [RUN_ID ...]
- cone facing: Combat.facing.cone per spell and enemies-in-reach bucket: casts, turned share, struck before/after per cast,
  struck share of the enemies in reach before/after.
- crit flag: Combat.damage.done rows with crit=1 per spec (spell rows only), crit share.
- tracked auras: Combat.metrics.aura (tracked=1) uptime per spec and spell over each party's window, mean over parties.
"""
import json, sqlite3, sys
from collections import defaultdict
db, pj = sys.argv[1], sys.argv[2]
runs = set(int(r) for r in sys.argv[3:])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True); q = con.execute
parties = [p for p in json.load(open(pj)) if not runs or p["run"] in runs]
SPEC = {10: "Brewmaster", 7: "Restoration", 1: "Arms", 11: "Feral", 4: "Outlaw"}
cls = {g: c for g, c in q("select guid, class from bot")}
win = {}
for p in parties:
    for pl in p["players"].values():
        win[int(pl["guid"])] = (p["start"], p["end"])
gl = ",".join(map(str, win)) or "0"
print("parties:", len(parties), [p["suffix"] for p in parties])
print("\n== cone facing (key start to first wipe)")
cone = defaultdict(lambda: [0, 0, 0, 0, 0])
for g, t, pl in q(f"select guid,t,payload from event where feature='facing' and type='cone' and guid in ({gl})"):
    if not (win[g][0] <= t <= win[g][1]):
        continue
    p = json.loads(pl); n = p["enemies"]; b = "3-4" if n <= 4 else "5-6" if n <= 6 else "7+"
    r = cone[(p["spell"], b)]; r[0] += 1; r[1] += p["turned"]; r[2] += p["before"]; r[3] += p["after"]; r[4] += n
for (s, b), r in sorted(cone.items()):
    print(f"  spell {s:>7} enemies {b:>4}: casts {r[0]:4d} turned {r[1]/r[0]:.2f} struck/cast {r[2]/r[0]:.2f} -> {r[3]/r[0]:.2f}"
          f"  share {r[2]/r[4]:.2f} -> {r[3]/r[4]:.2f}")
print("\n== crit flag on spell damage rows")
cr = defaultdict(lambda: [0, 0])
for g, t, pl in q(f"select guid,t,payload from event where feature='damage' and type='done' and guid in ({gl})"):
    if not (win[g][0] <= t <= win[g][1]):
        continue
    p = json.loads(pl)
    if p.get("kind") in ("spell", "periodic"):
        r = cr[SPEC.get(cls.get(g), "?")]; r[0] += 1; r[1] += 1 if p.get("crit") else 0
for s, r in sorted(cr.items()):
    print(f"  {s:12s} spell/periodic rows {r[0]:6d} crit {r[1]:6d} ({r[1]/max(r[0],1):.2f})")
print("\n== tracked aura uptime over the window (mean of the parties)")
up = defaultdict(list); apps = defaultdict(int)
for p in parties:
    for pl0 in p["players"].values():
        g = int(pl0["guid"]); s0, s1 = win[g]; on = {}; tot = defaultdict(int)
        for t, pl in q("select t,payload from event where guid=? and feature='metrics' and type='aura' and t between ? and ? order by t", (g, s0 - 600000, s1)):
            a = json.loads(pl)
            if not a.get("tracked"):
                continue
            sp = a["spell"]
            if a["what"] == "apply":
                on.setdefault(sp, max(t, s0))
                if t >= s0: apps[(SPEC.get(cls.get(g)), sp)] += 1
            elif sp in on:
                tot[sp] += max(0, t - on.pop(sp))
        for sp, t0 in on.items():
            tot[sp] += s1 - t0
        for sp in set(tot) | set(on):
            up[(SPEC.get(cls.get(g)), sp)].append(tot[sp] / (s1 - s0))
for (s, sp), v in sorted(up.items(), key=lambda x: (x[0][0] or "", -sum(x[1]))):
    print(f"  {s:12s} {sp:>8}: uptime {sum(v)/len(parties):.2f}  applications {apps[(s,sp)]}")
