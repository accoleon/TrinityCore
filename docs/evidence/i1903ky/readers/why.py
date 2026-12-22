#!/usr/bin/env python3
"""why.py DB RUN SUFFIX FROM TO: a party's pull decisions between two seconds after its key start (every `pull` row but the per-tick stand ones, plus wipes and deaths)."""
import sys, json, sqlite3
db, R, s, a, b = sys.argv[1], int(sys.argv[2]), sys.argv[3], float(sys.argv[4]), float(sys.argv[5])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = {g: x for g, x in c.execute("select guid,name from bot") if x[-2:] == s and x[:4] in ("Viad", "Kuko", "Tufl", "Tret", "Saed", "Kedr", "Brae", "Gelv", "Goug", "Teth")}
q = ",".join(map(str, n)); t0 = next(t for t, p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='run' and type='keystone' order by t", (R,)) if json.loads(p)["result"] == "running")
SKIP = ("stand", "stand_pack", "patrol_stand", "melee_gate", "leftover", "stats", "move_refused", "hold_spot", "healer_hold")
for t, g, f, ty, p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t between ? and ? and feature in ('pull','death','wipe') order by t", (R, t0 + a * 1000, t0 + b * 1000)):
    if ty in SKIP or (f == "death" and ty not in ("died", "revived")): continue
    d = json.loads(p)
    print(f"{(t - t0) / 1000:.1f} {n[g]} {f}.{ty}", {k: d[k] for k in ("result", "reason", "why", "waypoints", "tried", "name", "spawn_id", "route_pull", "pack", "victim", "added", "yd", "x", "y", "chosen", "beside", "candidates", "chain", "killer_name", "route_pulls", "pull") if k in d})
