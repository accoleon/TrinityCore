#!/usr/bin/env python3
"""pulls.py DB RUN GUIDE WORKDIR: each party's pulls beside the reference's. First hits are the run's `pull.engaged` rows (spawn id) from the key's start; the
reference's seconds are from its key start too (fight - 7.1). Per party up to The Hoardmonger's first pull: every route pull's first second and creatures, the order,
the creatures off the route, those engaged by 10, 20 and 30 s after the first hit on a member, health lost in 60 s and deaths; then the order over the whole key."""
import sys, json, sqlite3, re, collections as C
db, R, G, W = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot"))
MEM = ("Viad", "Kuko", "Tufl", "Tret", "Saed", "Kedr", "Brae", "Gelv", "Goug", "Teth"); ROUTE = {"new": {}, "old": {}}
for l in open(G):
    if m := re.match(r"route keystone(/blood)? (\d+) spawn ([\d,]+)", l):
        for sp in m[3].split(","): ROUTE["new" if m[1] else "old"][int(sp)] = int(m[2])
sys.argv = ["m", W + "/units.json", G.replace("guides/den-of-nalorakk.guide", "spawns.tsv"), G]
from match import units, S, pair
a, _ = pair(units); ref = {}
for i, u in enumerate(units):
    if i not in a and u["key"] != "318.10": continue
    sp = int(S[a[i][0]]["guid"]) if i in a else 11000557
    r = ROUTE["new"].get(11000594 if sp == 11000603 else sp)
    if r: ref.setdefault(r, []).append(u["first"] - 7.1)
K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running" and g in n and n[g][:4] in MEM: K.setdefault(n[g][-2:], (t, d["level"], d["instance_id"]))
out = {}
for s, (t0, lv, ins) in sorted(K.items()):
    q = ",".join(str(g) for g, x in n.items() if x[-2:] == s and x[:4] in MEM); kind = "old" if s[0] == "o" else "new"; way = ROUTE[kind]
    boss = c.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and opened_ms>=? and name='The Hoardmonger'", (R, ins, t0)).fetchone()[0]
    stop = boss or t0 + 2500000; E = {}
    for t, p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='pull' and type='engaged' and t>=? order by t", (R, t0)):
        d = json.loads(p); E.setdefault(d.get("guid"), ((t - t0) / 1000, d.get("spawn_id") or 0, d["entry"], d["name"], d.get("x"), d.get("y")))
    first = c.execute(f"select min(t) from event where run_id=? and guid in ({q}) and feature='damage' and type='taken' and json_extract(payload,'$.source_entry')>200000 and t>=?", (R, t0)).fetchone()[0]
    if first is None: continue
    lost = c.execute(f"select sum(json_extract(payload,'$.damage')) from event where run_id=? and guid in ({q}) and feature='damage' and type='taken' and t between ? and ?", (R, first, first + 60000)).fetchone()[0] or 0
    died = [(t - t0) / 1000 for t, in c.execute(f"select t from event where run_id=? and guid in ({q}) and feature='death' and type='died' and t>=? order by t", (R, t0))]
    f0 = (first - t0) / 1000; wave = [sum(1 for e in E.values() if e[0] <= f0 + k and e[1]) for k in (10, 20, 30)]
    pulls = {}; off = []
    for tt, sp, e, nm, x, y in E.values():
        r = way.get(sp)
        if r: pulls.setdefault(r, []).append((tt, sp))
        elif sp and e not in (241812, 244100, 246404) and tt * 1000 + t0 < stop: off.append((tt, nm, sp, x, y))
    before = sorted((min(v)[0], r) for r, v in pulls.items() if min(v)[0] * 1000 + t0 < stop)
    print(f"\n== {s} +{lv} {kind} route: first hit on a member {f0:.0f} s, engaged by 10/20/30 s {wave}, health lost in 60 s {lost / 1e6:.1f}M, deaths in 60 s {sum(f0 <= d <= f0 + 60 for d in died)}, "
          f"before the boss {sum(d * 1000 + t0 < stop for d in died)}, The Hoardmonger {'pulled %.0f s' % ((boss - t0) / 1000) if boss else 'not pulled'}")
    size = C.Counter(way.values())
    print("   order " + " > ".join(f"{r} @{t:.0f}s {len(pulls[r])}/{size[r]}" for t, r in before))
    print("   off the route: " + ("; ".join(f"{nm} {sp} @{t:.0f}s ({x:.0f},{y:.0f})" for t, nm, sp, x, y in off) or "none"))
    print("   whole key    " + " > ".join(str(r) for t, r in sorted((min(v)[0], r) for r, v in pulls.items())))
    if kind == "new": out[s] = {r: (min(v)[0], len(v)) for r, v in pulls.items()}
size = C.Counter(ROUTE["new"].values())
print("\npull | reference first hit s, creatures | " + " | ".join(out))
for r in sorted(size): print(r, "|", f"{min(ref[r]):.0f}, {len(ref[r])}" if r in ref else "-", "|", " | ".join(f"{o[r][0]:.0f}, {o[r][1]}" if r in o else "-" for o in out.values()), f"| of {size[r]}")
