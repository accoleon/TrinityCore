"""Every Raging Squall touch 1235641 while a single Rimeshatter 1263585 order was open, or on a kick step-in: the last 5 s of the member's soak, steer,
hazard, owner and step-in rows, with the squall's place.   soak_touch.py TMPDIR [all]"""
import json, math, sqlite3, sys
T = sys.argv[1]; n = 0; sums = dict(late=0, inside=0, total=0)
for f, run in (("qf", 2), ("po", 2), ("no", 3), ("qj", 2)):
    db = sqlite3.connect(f"file:{T}/{f}.sqlite?mode=ro", uri=True)
    for eid, inst, op, en in db.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3208 order by id", (run,)).fetchall():
        for g, name in db.execute("select guid,name from encounter_player where encounter=?", (eid,)).fetchall():
            for t, x, y, p in db.execute("select t,x,y,payload from event where run_id=? and guid=? and t between ? and ? and feature='knockback' and type='started' and payload like '%1235641%'", (run, g, op, en)).fetchall():
                d = json.loads(p); rows = []; order = None
                for t2, ft, ty, a, b, q in db.execute("select t,feature,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? order by t,id", (run, g, t - 6500, t + 50)):
                    e = json.loads(q)
                    if ft == "encounter" and ty == "soak":
                        if "soaker_rank" in e: order = (t2, e)
                        rows.append((t2, "soak " + (f"order d {e['distance']:.1f} left {e['remaining_ms']}" if "soaker_rank" in e else f"{e.get('role')} d {e.get('distance', 0):.1f} around {e.get('around')} in {e.get('inside_yd')} straight {e.get('straight_inside_yd')}"), a, b))
                    elif ty == "kick_step_in": rows.append((t2, "kick_step_in " + str(e.get("caster")), a, b))
                    elif ft == "avoid" and ty == "hazard" and e.get("what") in ("ground", "clear", "escape_again", "least_bad"): rows.append((t2, "escape " + e["what"] + " " + str(e.get("reach_entry", "")), a, b))
                    elif ft == "owner": rows.append((t2, f"owner {ty} {e.get('owner')}", a, b))
                if not order and not any("kick" in r[1] for r in rows): continue
                n += 1; ox, oy = d["origin_x"], d["origin_y"]
                print(f"{f} enc {eid} +{'24' if inst > 4 and f != 'qj' else '20'} {name} touched {(t - op) / 1000:.1f} s at {x:.1f},{y:.1f} squall {ox:.1f},{oy:.1f}")
                for t2, w, a, b in rows: print(f"     {(t2 - t) / 1000:+.1f} {w}" + (f" at {a:.1f},{b:.1f} ({math.hypot(a - ox, b - oy):.1f} from the squall)" if a else ""))
print(n, "touches")
