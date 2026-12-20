#!/usr/bin/env python3
"""Party readings of one keystone run from the slice telemetry: pulls (units engaged vs the committed pack), the
approach and boon rows, deaths, the incense time, the first boss pull and its kill. Usage: an.py DB RUN_ID SUFFIX"""
import json, sqlite3, sys

db, run_id, suffix = sys.argv[1], int(sys.argv[2]), sys.argv[3]
con = sqlite3.connect(db)
rows = con.execute(
    "select e.t, b.name, e.feature, e.type, e.payload from event e left join bot b on b.guid=e.guid "
    "where e.run_id=? order by e.t", (run_id,)).fetchall()
party = {f"{n}{suffix}" for n in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")}
start = next((t for t, n, f, ty, p in rows if n in party and ty == "keystone" and '"running"' in p), None)
if start is None:
    start = next(t for t, n, f, ty, p in rows if n in party)
group = None
pulls, cur = [], None
for t, n, f, ty, p in rows:
    if n not in party:
        continue
    d = json.loads(p) if p.startswith("{") else {}
    group = group or d.get("group")
    s = (t - start) / 1000.0
    if f == "pull" and ty == "pull" and d.get("result") == "pulling":
        cur = {"n": d["pull_n"], "t": s, "picker": d["picker"], "head": d["name"], "pack": set(d.get("pack_spawns", "").split(",")) - {""},
               "engaged": [], "out": [], "deaths": []}
        pulls.append(cur)
    elif f == "pull" and ty in ("approach", "chain", "route_pull", "walk_plan", "secure"):
        print(f"{s:7.1f} {n:13s} {ty:10s} " + json.dumps({k: v for k, v in d.items() if k not in ('group', 'instance_id')})[:420])
    elif f == "pull" and ty == "engaged" and cur:
        cur["engaged"].append(d.get("spawn_id"))
        if not d.get("in_pack"):
            cur["out"].append(f"{d['name']} {d.get('spawn_id')} @{s - cur['t']:.1f}s")
    elif f == "death" and ty == "died":
        print(f"{s:7.1f} {n:13s} DIED by {d.get('killer_name')} ({d.get('killer_entry')})")
        if cur:
            cur["deaths"].append(n)
    elif f == "boon" and ty in ("pick", "wait", "use"):
        print(f"{s:7.1f} {n:13s} boon {ty} " + json.dumps({k: v for k, v in d.items() if k not in ('group', 'instance_id')})[:300])
    elif f == "pull" and ty == "wipe" or f == "wipe" and ty == "wipe":
        print(f"{s:7.1f} {n:13s} WIPE {p[:160]}")
print()
print("pull  t(s)  picker      head                  pack engaged  not-in-pack (time after pull)       deaths")
for p in pulls:
    print(f"{p['n']:4d} {p['t']:6.1f}  {p['picker']:10s}  {p['head'][:20]:20s} {len(p['pack']):4d} {len(set(p['engaged'])):7d}  "
          f"{'; '.join(p['out'])[:60]:60s} {','.join(p['deaths'])}")
