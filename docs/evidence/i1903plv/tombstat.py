"""tombstat.py DB...: per set the Glacial Tomb waves with a Pulverize within 10 s: life of each member's tomb, spare seconds before the strike, hits, deaths."""
import sqlite3, sys, json, math, collections, statistics as st
allrows = []
for db in sys.argv[1:]:
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); name = db.split("/")[-1][:3]
    runs = {}
    for i, inst, m in c.execute("select id,instance_id,started_ms from keystone_run order by id"): runs[inst] = (i, m)
    unit = {i: (low, e) for i, low, e in c.execute("select id,low,entry from unit where entry in (246591,241869)")}
    rows, casts, hitwaves = [], 0, []
    casted = c.execute("select t,payload from event_row where type='enemy_cast' and payload like '%1240280%' order by t").fetchall()
    for k, (inst, (run, m)) in enumerate(sorted(runs.items())):
        mem = {g: (n, ro, s) for g, n, ro, s in c.execute("select guid,name,role,spec from keystone_member where keystone_run=?", (run,))}
        lands = []
        for t, pl in casted:
            if json.loads(pl).get("instance_id") != inst: continue
            if not lands or t - lands[-1] > 3000: lands.append(t)
            else: lands[-1] = t
        hit = collections.defaultdict(list)
        for t, g, d, mx, kl, ab in c.execute("select t,guid,health_removed,max_hp,killed,absorbed from damage_taken where instance_id=? and spell=1240280", (inst,)): hit[g].append((t, d / max(mx, 1), kl))
        for g in hit:
            for t, *_ in hit[g]:
                if not any(abs(t - l) < 700 for l in lands): lands.append(t)
        lands.sort()
        tombs = [(unit[u][0], x, y, b, e) for u, b, e, x, y in c.execute("select unit,begin_ms,end_ms,begin_x,begin_y from creature_combat where instance_id=?", (inst,)) if unit.get(u, (0, 0))[1] == 246591]
        strike = lambda t: next((l for l in lands if t + 3000 < l < t + 10500), None)
        waves = collections.defaultdict(list)
        for tb in tombs:
            w = next((q for q in waves if abs(q - tb[3]) < 1500), tb[3]); waves[w].append(tb)
        dead = [(t, g) for t, g in c.execute("select t,guid from event_row where instance_id=? and type='died'", (inst,))]
        for w, tbs in waves.items():
            l = strike(w)
            if not l: continue
            casts += 1; used = set(); row = {}
            for low, x, y, b, e in sorted(tbs):
                best = None
                for g in mem:
                    if g in used: continue
                    p = c.execute("select x,y from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1", (g, b - 1500, b + 1500, b)).fetchone()
                    if p and (best is None or math.hypot(p[0]/100 - x, p[1]/100 - y) < best[0]): best = (math.hypot(p[0]/100 - x, p[1]/100 - y), g)
                if not best or best[0] > 4: continue
                g = best[1]; used.add(g)
                h = next((q for q in hit[g] if abs(q[0] - l) < 700), None)
                row[g] = (((e or l + 9000) - b) / 1000, (l - (e or l + 9000)) / 1000, h)
                rows.append((mem[g][1], mem[g][2]) + row[g] + (len(tbs),))
            if any(r[2] and mem[g][1] != "tank" for g, r in row.items()):
                hitwaves.append(w); print(f"{name} {chr(97+k)} wave {(w-m)/1000:.0f} strike +{(l-w)/1000:.1f} tombs {len(tbs)}: " + "; ".join(f"{mem[g][0][:6]}/{mem[g][2]} life {a:.1f} spare {b:.1f}" + (f" HIT {100*h[1]:.0f}%{' KILLED' if h[2] else ''}" if h else "") for g, (a, b, h) in sorted(row.items(), key=lambda q: q[1][0])))
    non = [r for r in rows if r[0] != "tank"]
    q = lambda v: f"med {st.median(v):.1f} p75 {sorted(v)[int(.75*(len(v)-1))]:.1f} p90 {sorted(v)[int(.9*(len(v)-1))]:.1f}" if v else "-"
    print(f"== {name}: waves with a strike {casts}, with a hit off the tank {sum(1 for _ in hitwaves)}; tombs {len(rows)} (off the tank {len(non)}); life off tank {q([r[2] for r in non])}; tank {q([r[2] for r in rows if r[0]=='tank'])}; held at strike {sum(r[3]<=0 for r in non)}, freed under 1.5 s before {sum(0<r[3]<1.5 for r in non)}; hits off tank {sum(bool(r[4]) for r in non)} deaths {sum(bool(r[4] and r[4][2]) for r in non)}; tank hits {sum(bool(r[4]) for r in rows if r[0]=='tank')}")
    byn = collections.defaultdict(list)
    for r in non: byn[r[1]].append(r[2])
    print("   life by spec", {k: (len(v), round(st.median(v), 1), round(sorted(v)[int(.9*(len(v)-1))], 1)) for k, v in sorted(byn.items())})
