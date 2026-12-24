"""hits.py DB...: each Pulverize hit: the member's tomb, its stay_for_prison and hazard rows from the cast's start to the hit, its defensives."""
import sys, json, sqlite3, collections, math
from tombs import tombs
until = 100000; a = sys.argv[1:]
if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
N = collections.Counter()
for db in a:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    _, T = tombs(db, until)
    for kid, i, s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?", (R,)).fetchall():
        mem = {g: (n, ro) for g, n, ro in q.execute("select guid,name,role from keystone_member where keystone_run=?", (kid,))}
        for t, g, d, mx, k, src in q.execute("select t,guid,damage+absorbed,max_hp,killed,source from damage_taken where run_id=? and instance_id=? and spell=1240280 and damage+absorbed>0 and t<? order by t", (R, i, s + until * 1000)).fetchall():
            if g not in mem: continue
            r = next((r for r in T if r["key"] == kid and r["name"] == mem[g][0] and r["land"] and abs(r["t"] + r["land"] - (t - s) / 1000) < .8), None)
            kind = "no tomb" if not r else "in time" if r["spare"] >= 0 else "held at the hit" if r["end"] is None or r["end"] >= r["land"] - .1 else "freed too late"
            rows = []
            for tt, ty, f, pl in q.execute("select t,type,feature,payload from event_row where run_id=? and guid=? and t between ? and ? order by t", (R, g, t - 4600, t + 100)):
                p = json.loads(pl)
                if ty == "hazard": rows.append((round((tt - t) / 1000, 1), p.get("what"), *[p[x] for x in ("spell", "cast_left_ms", "path_yd", "why", "reason", "late") if x in p]))
                elif ty in ("defensive", "external") or (ty == "order" and p.get("kind") in ("defensive", "external")): rows.append((round((tt - t) / 1000, 1), ty, p.get("spell_name"), p.get("state", ""), p.get("reason", "")))
            stay = any(x[1] == "stay_for_prison" for x in rows)
            N[kind, mem[g][1], "stayed" if stay else "", "KILLED" if k else ""] += 1
            P = [f"{(tt-t)/1000:.1f}:{math.hypot(x-ax, y-ay)/100:.0f}" for tt, x, y, ax, ay in q.execute("select m.t,m.x,m.y,c.x,c.y from member_sample m join creature_sample c on c.run_id=m.run_id and c.instance_id=m.instance_id and c.unit=? and c.t between m.t-600 and m.t+600 where m.run_id=? and m.guid=? and m.t between ? and ? group by m.t order by m.t", (src, R, g, t - 6000, t + 200))]
            print(db[-11:-7], kid, round((t - s) / 1000), mem[g][0][:4], mem[g][1], f"{100*d/mx:.0f}%", "KILLED" if k else "", kind, r and (round(r["end"] or 99, 1), round(r["land"], 1)), "yd", *P, "|", *rows)
for k, v in sorted(N.items()): print(v, k)
