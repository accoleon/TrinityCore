#!/usr/bin/env python3
"""Route pull 10's gather window of one party: melee taken by the tank and by the other members (who the drawn creatures
attack), the tank's lowest health, heals per second and the tank's casts. Usage: gather.py DB RUN_ID SUFFIX T0 T1 (seconds
from the keystone start)."""
import json, sqlite3, sys, collections
db, run, suf, t0, t1 = sys.argv[1], int(sys.argv[2]), sys.argv[3], float(sys.argv[4]), float(sys.argv[5])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
party = {f"{n}{suf}" for n in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")}
rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? order by e.t", (run,)).fetchall()
start = next(t for t, n, f, ty, p in rows if n in party and ty == "keystone" and '"running"' in p)
melee = collections.Counter(); allin = collections.Counter(); heal = collections.Counter(); minhp = {}; casts = collections.Counter()
for t, n, f, ty, p in rows:
    if n not in party: continue
    s = (t - start) / 1000
    if not t0 <= s <= t1: continue
    d = json.loads(p) if p.startswith("{") else {}
    tank = n.startswith("Viadok")
    if f == "damage" and ty == "taken":
        amt = d.get("damage", 0) + d.get("absorbed", 0)
        allin["tank" if tank else "others"] += amt
        if d.get("kind") == "melee": melee["tank" if tank else "others"] += amt
        if tank: minhp[n] = min(minhp.get(n, 100), 100 * (d["hp"]) / d["max_hp"])
    elif f == "heal" and ty == "done": heal["tank_self" if tank else ("healer" if n.startswith("Kukokarn") else "dps")] += d.get("effective", 0)
    elif f == "rotation" and ty == "cast_verified" and tank: casts[d.get("spell")] += 1
dur = t1 - t0
print(f"window {t0}-{t1} s ({dur:.1f} s)")
print(f"melee taken: tank {melee['tank']/1e3:.0f}k, other members {melee['others']/1e3:.0f}k ({100*melee['others']/max(1,melee['tank']+melee['others']):.0f}% of all melee)")
print(f"all taken: tank {allin['tank']/dur/1e3:.0f}k/s, other members {allin['others']/dur/1e3:.0f}k/s")
print(f"heals: healer {heal['healer']/dur/1e3:.0f}k/s, tank self {heal['tank_self']/dur/1e3:.0f}k/s, dps {heal['dps']/dur/1e3:.0f}k/s; tank lowest health {min(minhp.values()) if minhp else 100:.0f}%")
print("tank casts:", dict(casts.most_common()))
