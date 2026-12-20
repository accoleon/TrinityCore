#!/usr/bin/env python3
"""Melee spot at the first stand: for each Arms Cleave 845 and Feral Swipe 106785 cast (stand to +30 s), the hits it
made (damage rows of that spell from the caster in the 800 ms before its verified row: the row comes after the damage), the caster's distance to the tank and to its target,
and the tank's facing side the caster stands on (from the tank's latest spacing geometry row). Pooled hits per cast by
distance-to-tank bin and by side.
Usage: spot.py DB RUN:SUF,SUF ..."""
import json, math, sqlite3, sys
from collections import defaultdict
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
names = {g: n for g, n in con.execute("select guid,name from bot")}
by = {n: g for g, n in names.items()}
SPELLS = {"Tretrarreis": (845,), "Tuflashor": (106785, 285381, 1269300)}
agg = defaultdict(lambda: defaultdict(list))


def g_of(base, suf):
    for n, g in by.items():
        if n.endswith(suf) and n.startswith(base[:7]) and len(n) - len(suf) <= len(base):
            return g


def nearest_pos(g, run, t):
    r = con.execute("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by abs(t-?) limit 1", (run, g, t - 1500, t + 1500, t)).fetchone()
    return r


def tank_facing(g, run, t):
    r = con.execute("select payload from event where run_id=? and guid=? and feature='spacing' and type='posture' and json_extract(payload,'$.what')='geometry' and t between ? and ? order by t desc limit 1", (run, g, t - 3000, t)).fetchone()
    return json.loads(r[0])["facing"] if r else None


for spec in sys.argv[2:]:
    run, sufs = spec.split(":"); run = int(run)
    for suf in sufs.split(","):
        tank = g_of("Viadok", suf)
        st = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank)):
            d = json.loads(p)
            if d.get("chain") == 12 and d.get("result") == "stand":
                st = t; break
        if not st:
            continue
        for base, spells in SPELLS.items():
            g = g_of(base, suf)
            for t, x, y, p in con.execute("select t,x,y,payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?", (run, g, st, st + 30000)):
                d = json.loads(p)
                if d["spell"] not in spells:
                    continue
                hits = con.execute("select count(*) from event where run_id=? and guid=? and feature='damage' and type='done' and t between ? and ? and json_extract(payload,'$.spell')=? ", (run, g, t - 800, t + 50, d["spell"])).fetchone()[0]
                if not hits:
                    continue
                tp = nearest_pos(tank, run, t)
                if x is None or not tp:
                    continue
                dt = math.hypot(x - tp[1], y - tp[2])
                f = tank_facing(tank, run, t)
                side = "?"
                if f is not None and dt > 1.0:
                    ang = (math.degrees(math.atan2(y - tp[2], x - tp[1]) - f) + 180) % 360 - 180
                    side = "front" if abs(ang) <= 90 else "behind"
                why = con.execute("select json_extract(payload,'$.reason') from event where run_id=? and guid=? and feature='target' and type='assist' and t<=? order by t desc limit 1", (run, g, t)).fetchone()
                why = (why[0] or "?") if why else "?"
                why = "guard order" if "guard order" in why else why
                if dt >= 10:
                    agg[base][("far_why", why[:28])].append(hits)
                b = "0-3" if dt < 3 else "3-6" if dt < 6 else "6-10" if dt < 10 else "10+"
                agg[base][("tank_yd", b)].append(hits)
                agg[base][("side", side)].append(hits)
                agg[base][("target_yd", "<3" if d.get("cast_distance", 0) < 3 else "3-5" if d.get("cast_distance", 0) < 5 else "5+")].append(hits)
                agg[base][("all", "")].append(hits)
for base, rows in agg.items():
    print(base, "Cleave" if base.startswith("Tre") else "Swipe")
    for k in sorted(rows):
        v = rows[k]
        print(f"   {k[0]:9s} {k[1]:7s} casts {len(v):4d}  hits/cast {sum(v) / len(v):5.1f}")
