"""Who owned the member's feet at each Raging Squall touch: the last movement claim not released, the walk rows of the last 2 s, how the distance
to the creature that struck changed (the knockback row's origin against the member's places).  squall_owner.py TMPDIR"""
import json, sqlite3, sys, math, collections
T = sys.argv[1]; C = collections.Counter()
for f, run in (("qf", 2), ("po", 2), ("no", 3), ("qj", 2)):
    db = sqlite3.connect(f"file:{T}/{f}.sqlite?mode=ro", uri=True)
    for eid, inst, op, end in db.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3208 order by instance_id,opened_ms", (run,)).fetchall():
        pl = {g: (n, ro) for g, n, ro in db.execute("select guid,name,role from encounter_player where encounter=?", (eid,))}
        for t, g, p in db.execute("select t,guid,payload from event where run_id=? and t between ? and ? and guid in (%s) and feature='damage' and type='taken' and payload like '%%:1235641,%%' order by t" % ",".join(map(str, pl)), (run, op, end)).fetchall():
            d = json.loads(p); own = {}; rows = []; origin = None; pos = []
            for t2, f2, ty, x, y, p2 in db.execute("select t,feature,type,x,y,payload from event where guid=? and t between ? and ? order by t,id", (g, t - 8000, t + 120)):
                q = json.loads(p2)
                if x: pos.append(((t2 - t) / 1000, x, y))
                if f2 == "owner" and ty == "claim" and t2 < t: own[q["owner"]] = q["caller"]
                if f2 == "owner" and ty == "release" and t2 < t: own.pop(q["owner"], None)
                if f2 == "knockback" and ty == "started" and q.get("spell") == 1235641: origin = (q["origin_x"], q["origin_y"])
                if t - 2500 <= t2 <= t and (f2, ty) in (("avoid", "hazard"), ("encounter", "soak"), ("encounter", "stand"), ("steer", "leg"), ("knockback", "started"), ("spacing", "posture"), ("spacing", "step_back"), ("encounter", "move_ability"), ("encounter", "move")):
                    if q.get("what") in ("reach_seen", "clear", "arena_sample", "geometry", "melee", "ranged"): continue
                    rows.append(f"{(t2 - t) / 1000:.1f}:{ty}:{q.get('what') or q.get('role') or q.get('caller') or q.get('spell')}")
            yd = " ".join(f"{a:.1f}s={math.hypot(x - origin[0], y - origin[1]):.1f}" for a, x, y in pos[::max(1, len(pos) // 7)] if a > -5) if origin else "no origin row"
            who = ",".join(own) or "none"; C[(("+24" if inst > 4 else "+20"), pl[g][1], who)] += 1
            print(f"{f} enc {eid} {pl[g][0]} {pl[g][1]} {(t - op) / 1000:.1f} killed {d['killed']} | feet: {who} | yards to it: {yd} | {' '.join(rows[-9:])}")
for k, v in C.most_common(): print(v, *k)
