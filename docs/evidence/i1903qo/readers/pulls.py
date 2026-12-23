"""Every +24 Sentinel of Winter pull of the recorded sets: result, boss health over time, damage and healing a second, deaths with the
last 10 s of hits, the health before, defensives of the member, healer's cooldowns and mana.  pulls.py TMPDIR"""
import json, sqlite3, sys, collections
T = sys.argv[1]
NAMES = json.load(open(sys.argv[2])) if len(sys.argv) > 2 else {}
def nm(s): return f"{s}{' ' + NAMES[str(s)] if str(s) in NAMES else ''}"
for f, run in (("qf", 2), ("po", 2), ("no", 3)):
    db = sqlite3.connect(f"file:{T}/{f}.sqlite?mode=ro", uri=True)
    r0 = db.execute("select started_ms from run where run_id=?", (run,)).fetchone()[0]
    for eid, inst, op, end, res in db.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3208 and instance_id>4 order by opened_ms", (run,)).fetchall():
        pl = {g: (n, s, ro) for g, n, s, ro in db.execute("select guid,name,spec,role from encounter_player where encounter=?", (eid,))}
        L = (end - op) / 1000
        print(f"\n#### {f} enc {eid} inst {inst} t={(op - r0) / 1000:.0f} length {L:.1f} {res}")
        for k in ("damage", "healing", "taken"):
            pass
        for g, (n, s, ro) in pl.items():
            row = dict(db.execute("select kind,sum(amount) from encounter_spell where encounter=? and guid=? group by kind", (eid, g)).fetchall())
            print(f"  {n:11} spec {s} {ro}: " + " ".join(f"{k} {v / L / 1000:.0f}k/s" for k, v in row.items()))
        ev = db.execute("select t,guid,feature,type,payload from event where run_id=? and t between ? and ? and guid in (%s) and subsystem='Combat' and ((feature='damage' and type='taken') or (feature='death' and type='died') or (feature='cooldown') or (feature='death' and type='revived') or feature='heal' and type='done') order by t,id" % ",".join(map(str, pl)), (run, op - 60000, end + 500)).fetchall()
        dead = [e for e in ev if e[3] == "died" and e[0] >= op]
        for t, g, _, _, p in dead:
            p = json.loads(p)
            print(f"  DEATH {(t - op) / 1000:6.1f} {pl[g][0]} {pl[g][2]} by {p.get('killer_name')} mana_before {p.get('mana_before'):.0f}")
            agg = collections.OrderedDict(); hp = None; heals = 0
            for t2, g2, fe, ty, p2 in ev:
                if g2 == g and t - 10000 <= t2 <= t + 50 and ty == "taken":
                    q = json.loads(p2)
                    if hp is None: hp = (q["hp"], q["max_hp"])
                    a = agg.setdefault(q["spell"], [0, 0, 0, 0]); a[0] += 1; a[1] += q["damage"] + 0; a[2] += q["absorbed"]; a[3] = max(a[3], q["damage"])
                    last = q
            for t2, g2, fe, ty, p2 in ev:
                if ty == "done" and t - 10000 <= t2 <= t:
                    q = json.loads(p2)
                    if q["target_guid"] == next((json.loads(x[4])["target_guid"] for x in ev if x[3] == "done" and json.loads(x[4])["target"] == pl[g][0]), None): heals += q["effective"]
            if hp:
                print(f"      10 s before: {hp[0] / 1000:.0f}k of {hp[1] / 1000:.0f}k; healed {heals / 1000:.0f}k; last hit {nm(last['spell'])} {last['damage'] / 1000:.0f}k of original {last['original'] / 1000:.0f}k")
                print("      " + "; ".join(f"{nm(s)} x{a[0]} {a[1] / 1000:.0f}k abs {a[2] / 1000:.0f}k max {a[3] / 1000:.0f}k" for s, a in sorted(agg.items(), key=lambda x: -x[1][1])))
            own = [f"{(t2 - t) / 1000:.0f}:{nm(json.loads(p2)['spell'])}" for t2, g2, fe, ty, p2 in ev if g2 == g and fe == "cooldown" and ty == "cast" and t - 60000 <= t2 <= t]
            print("      own cooldowns 60 s: " + ", ".join(own))
            hg = [x for x in pl if pl[x][2] == "healer"]
            if hg and hg[0] != g:
                print("      healer cooldowns 60 s: " + ", ".join(f"{(t2 - t) / 1000:.0f}:{nm(json.loads(p2)['spell'])}" for t2, g2, fe, ty, p2 in ev if g2 == hg[0] and fe == "cooldown" and ty == "cast" and t - 60000 <= t2 <= t))
