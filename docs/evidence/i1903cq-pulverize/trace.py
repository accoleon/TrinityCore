"""trace.py DB [--until S] [--max N]: each tomb with a Pulverize to come that was not broken in time to walk out: per second the tomb's
health, who struck it, and every member (rooted, yards to the tomb, yards to the Avatar, its target); the orders to it."""
import sys, json, math, collections, sqlite3, bisect
from tombs import tombs, REACH
a = sys.argv[1:]; until = 100000; most = 99
if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
if "--max" in a: j = a.index("--max"); most = int(a[j + 1]); del a[j:j + 2]
for db in a:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    un = {i: (e, n, l) for i, e, n, l in q.execute("select id,entry,name,low from unit")}
    K, T = tombs(db, until)
    bad = [r for r in T if r["land"] and r["inside"] and r["spare"] < 0]
    for r in bad[:most]:
        i, s = q.execute("select instance_id,started_ms from keystone_run where id=?", (r["key"],)).fetchone()
        mem = {g: (n, ro) for g, n, ro in q.execute("select guid,name,role from keystone_member where keystone_run=?", (r["key"],))}
        t0 = s + r["t"] * 1000; hi = t0 + min(max(r["end"] or 14, r["land"]) + 1, 15) * 1000
        me = next(g for g in mem if mem[g][0] == r["name"])
        print(f"\n### {db[-11:]} key {r['key']} {r['t']:.0f} s {r['name']} {r['role']} stood {r['end']} strike at {r['land']:.1f} yd {r['yd']:.1f} hit {r['hit']} killed {r['killed']}")
        P = collections.defaultdict(list)
        for t, g, x, y, hp, tg, sp in q.execute("select t,guid,x,y,hp,target,spell from member_sample where run_id=? and instance_id=? and t between ? and ? order by t", (R, i, t0 - 500, hi)): P[g].append((t, x / 100, y / 100, hp, tg, sp))
        C = collections.defaultdict(list)
        for t, u, x, y, hp, mh, sp in q.execute("select t,unit,x,y,hp,max_hp,spell from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t", (R, i, t0 - 200, hi)): C[u].append((t, x / 100, y / 100, hp, mh, sp))
        near = lambda L, t: min(L, key=lambda v: abs(v[0] - t)) if L else None
        p = near(P[me], t0)
        cand = [(math.hypot(x - p[1], y - p[2]) + (abs(e - t0 - (r["end"] or 0) * 1000) / 1000 if e else 1), u) for u, x, y, e in q.execute(
            "select unit,begin_x,begin_y,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ?", (R, i, t0 - 400, t0 + 1000)) if un[u][0] == 246591 and C.get(u)]
        if not cand: print("no tomb"); continue
        u = min(cand)[1]; X = C[u][0]
        H = collections.defaultdict(collections.Counter)
        for t, g, am in q.execute("select t,guid,amount from damage_done where run_id=? and instance_id=? and t between ? and ? and target=?", (R, i, t0 - 200, hi, u)): H[int((t - t0) // 1000)][mem.get(g, ("?",))[0][:4]] += am or 0
        rt = collections.defaultdict(list)
        for t, g, pl in q.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type='hazard' and payload like '%root_%'", (R, i, t0 - 30000, hi)): rt[g].append((t, "root_held" in pl))
        av = [L for v, L in C.items() if un[v][0] == 241869]
        for k in range(int((hi - t0) // 1000) + 1):
            t = t0 + k * 1000 + 500; c = near(C[u], t)
            live = abs(c[0] - t) < 1300
            row = []
            for g, (n, ro) in mem.items():
                v = near(P[g], t)
                if not v: continue
                held = ([h for a_, h in rt[g] if a_ <= t] or [False])[-1]
                A = near(av[0], t) if av else None
                row.append(f"{n[:4]}{'*' if held else ''}{' DEAD' if not v[3] else ''} {math.hypot(v[1]-X[1], v[2]-X[2]):.0f}/{math.hypot(v[1]-A[1], v[2]-A[2]) if A else -1:.0f} {'TOMB' if v[4]==u else (un.get(v[4],(0,'-'))[1][:8] + (str(un[v[4]][2]%1000) if v[4] in un and un[v[4]][0]==246591 else ''))} {v[5] or ''}")
            print(f"+{k:2} tomb {100*c[3]/c[4] if live else 0:3.0f}% {dict((n, round(v/c[4]*100)) for n, v in H[k].items())} | " + " | ".join(row) + (f" | Avatar {near(av[0],t)[5]}" if av else ""))
        O = collections.defaultdict(list)
        for t, pl in q.execute("select t,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type='order' and payload like '%\"target_entry\":246591%' order by t", (R, i, t0 - 200, hi)):
            d = json.loads(pl)
            if d["target_guid"] == un[u][2]: O[d["bot"][:4], d["order_id"]].append((round((t - t0) / 1000, 1), d["state"], d["reason"]))
        for k, v in O.items(): print("  order", k[0], v)
