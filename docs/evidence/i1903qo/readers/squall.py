"""Every Raging Squall touch (1235641) of every recorded Sentinel pull: when in the cycle, the member's health, and its movement rows before it.
squall.py TMPDIR [rows] [seconds]"""
import json, sqlite3, sys, math
T = sys.argv[1]; full = len(sys.argv) > 2; back = float(sys.argv[3]) if len(sys.argv) > 3 else 6
tot = {}
for f, run in (("qf", 2), ("po", 2), ("no", 3), ("qj", 2)):
    db = sqlite3.connect(f"file:{T}/{f}.sqlite?mode=ro", uri=True)
    for eid, inst, op, end, res in db.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3208 order by instance_id,opened_ms", (run,)).fetchall():
        pl = {g: (n, ro) for g, n, ro in db.execute("select guid,name,role from encounter_player where encounter=?", (eid,))}
        gs = ",".join(map(str, pl))
        casts = [(t - op) / 1000 for t, p in db.execute("select t,payload from event where run_id=? and t between ? and ? and feature='timeline' and type='enemy_cast_begin' and payload like '%1235656%'", (run, op, end)) if json.loads(p).get("instance_id") == inst and json.loads(p).get("spell") == 1235656]
        lv = "+24" if inst > 4 and f != "qj" else "+20"
        for t, g, x, y, p in db.execute(f"select t,guid,x,y,payload from event where run_id=? and t between ? and ? and guid in ({gs}) and feature='damage' and type='taken' and payload like '%:1235641,%' order by t", (run, op, end)).fetchall():
            d = json.loads(p); s = (t - op) / 1000
            storm = [c for c in casts if c <= s]
            print(f"{lv} {f} enc {eid} {pl[g][0]} {pl[g][1]} at {s:.1f} s ({s - storm[-1]:.1f} s after storm {len(storm)})" if storm else f"{lv} {f} enc {eid} {pl[g][0]} {pl[g][1]} at {s:.1f} s (before storm 1)", f"hit {d['damage'] / 1000:.0f}k abs {d['absorbed'] / 1000:.0f}k killed {d['killed']} at {x:.1f},{y:.1f}")
            tot.setdefault(lv, []).append(d["killed"])
            if full:
                for t2, s2, f2, ty, x2, y2, p2 in db.execute("select t,subsystem,feature,type,x,y,payload from event where guid=? and t between ? and ? order by t,id", (g, t - back * 1000, t + 300)):
                    if f2 in ("metrics", "heal", "rotation", "facing", "damage", "cooldown", "dispel", "target") : continue
                    print(f"     {(t2 - t) / 1000:6.2f} {x2 or 0:.1f},{y2 or 0:.1f} {f2}/{ty} {p2[:380]}")
print({k: (len(v), sum(v)) for k, v in tot.items()})
