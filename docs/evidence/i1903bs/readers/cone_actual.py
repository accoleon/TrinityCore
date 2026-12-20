#!/usr/bin/env python3
"""Combat.facing.cone's predicted struck count against the damage rows: distinct targets of the same spell's damage
(Cleave 845, Breath of Fire 115181, Ravage 441591, Overwhelming Force 452333 after Tiger Palm / Blackout Kick) by the same
bot within 0-600 ms. Usage: cone_actual.py DB"""
import sqlite3, json, sys, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
DMG = {845: 845, 115181: 115181, 441591: 441591, 100780: 452333, 205523: 452333}
agg = collections.defaultdict(lambda: [0, 0, 0, 0])
for g, t, pl in con.execute("select guid,t,payload from event where feature='facing' and type='cone'"):
    p = json.loads(pl); s = p["spell"]
    n = p["enemies"]; b = "3-4" if n <= 4 else "5-6" if n <= 6 else "7+"
    hit = {json.loads(x)["target_guid"] for (x,) in con.execute(
        "select payload from event where guid=? and feature='damage' and type='done' and t between ? and ? and json_extract(payload,'$.spell')=?",
        (g, t, t + 600, DMG[s]))}
    r = agg[(s, b, p["turned"])]; r[0] += 1; r[1] += p["after"]; r[2] += len(hit); r[3] += n
for (s, b, tu), r in sorted(agg.items()):
    print(f"spell {s:>7} enemies {b:>4} turned {tu}: casts {r[0]:4d} predicted {r[1]/r[0]:.2f} struck (damage rows) {r[2]/r[0]:.2f} of {r[3]/r[0]:.2f} in reach")
