"""Where each member stood as every Raging Squall 1235623 began (its impact lands there 3 s later): the yards to the boss, and to the next stand
of the boss (the tank_at spot of Shattering Frostspike and after, 4572-4580,-5185..-5190: the north wall).   squall_drop.py TMPDIR"""
import json, math, sqlite3, sys, collections
T = sys.argv[1]; NORTH = (4574.0, -5187.5); tot = collections.defaultdict(lambda: [0, 0])
for f, run in (("qf", 2), ("po", 2), ("no", 3), ("qj", 2)):
    db = sqlite3.connect(f"file:{T}/{f}.sqlite?mode=ro", uri=True)
    for eid, inst, op, en in db.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3208 order by id", (run,)).fetchall():
        pl = {g: (n, r) for g, n, r in db.execute("select guid,name,role from encounter_player where encounter=?", (eid,))}
        out = []
        for t, p in db.execute("select t,payload from event where run_id=? and t between ? and ? and type='enemy_cast_begin' and payload like '%1235623%'", (run, op, en)).fetchall():
            d = json.loads(p)
            if d["spell"] != 1235623 or d["instance_id"] != inst: continue
            row = []
            for g, (n, ro) in pl.items():
                a = db.execute("select t,x,y from event where guid=? and t between ? and ? and x is not null order by t desc limit 1", (g, t - 6000, t + 60)).fetchone()
                if not a: continue
                yb, yn = math.hypot(a[1] - d["caster_x"], a[2] - d["caster_y"]), math.hypot(a[1] - NORTH[0], a[2] - NORTH[1])
                near = yn < 14; k = ("+24" if inst > 4 and f != "qj" else "+20", ro); tot[k][0] += 1; tot[k][1] += near
                row.append(f"{ro}{'*' if near else ''} {yb:.0f}/{yn:.0f}")
            out.append(f"   {(t - op) / 1000:.0f} s boss {d['caster_x']:.0f},{d['caster_y']:.0f}: " + "  ".join(row))
        print(f"{f} enc {eid} inst {inst}  (yards to the boss / to the north stand)"); print("\n".join(out))
for k, (n, a) in sorted(tot.items()): print(k, f"{a} of {n} drops within 14 yd of the north stand")
