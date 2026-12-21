#!/usr/bin/env python3
"""Insatiable Hunger 1238801 and its dispels per party over the first MIN minutes of each key: each Insatiable Hunger
landing (its applications on members within 1 s) opens a 30 s window; the dispels of 1238801 in it by dispeller spec, the
first one's delay from the landing, and the members carrying it. Also every dispel of the window's party by spec.
Usage: dispels.py DB RUN [MIN]"""
import collections, json, sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
mins = float(sys.argv[3]) if len(sys.argv) > 3 else 25
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
SPEC = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
names = {g: n for g, n in c.execute("select guid,name from bot")}
spec = lambda n: next((v for k, v in SPEC.items() if n and n.startswith(k)), "?")
start, level, sfxof = {}, {}, {}
for g, t, p in c.execute("select guid,t,payload from event where run_id=? and type='keystone' and json_extract(payload,'$.result')='running'", (run,)):
    d = json.loads(p)
    if d["group"] not in start:
        start[d["group"]] = t; level[d["group"]] = d.get("level"); sfxof[d["group"]] = names.get(g, "??")[-2:]
agg = collections.defaultdict(list)
print("party key  IH-landings  per landing (s from the key start: members hit, dispels in 30 s by spec, first dispel delay s)")
for grp, t0 in sorted(start.items(), key=lambda x: sfxof[x[0]]):
    sfx = sfxof[grp]
    members = [g for g, n in names.items() if n.endswith(sfx) and spec(n) != "?"]
    q = ",".join("?" * len(members))
    apps = [t for t, in c.execute(f"select t from event where run_id=? and feature='dispel' and type='applied' and guid in ({q}) and json_extract(payload,'$.aura')=1238801 and t between ? and ? order by t", (run, *members, t0, t0 + mins * 60000))]
    land = []
    for t in apps:
        if land and t - land[-1][0] <= 1000:
            land[-1][1] += 1
        else:
            land.append([t, 1])
    disp = {}
    for t, p in c.execute(f"select t,payload from event where run_id=? and feature='dispel' and type='cast' and guid in ({q}) and t between ? and ?", (run, *members, t0, t0 + mins * 60000 + 30000)):
        d = json.loads(p)
        disp[(t, d.get("dispeller"), d.get("target"))] = d
    out = []
    for lt, n in land:
        w = [(t, d) for (t, _, _), d in disp.items() if lt <= t <= lt + 30000 and d.get("aura") == 1238801]
        by = collections.Counter(spec(d.get("dispeller")) for _, d in w)
        first = min((t for t, _ in w), default=None)
        agg[(level[grp], "landings")].append(1)
        agg[(level[grp], "dispels")].append(len(w))
        for s in ("Restoration", "Feral", "Brewmaster"):
            agg[(level[grp], s)].append(by.get(s, 0))
        out.append(f"{(lt - t0) / 1000:.0f}s:{n}m " + "/".join(f"{k[:5]}{v}" for k, v in by.items()) + (f" +{(first - lt) / 1000:.1f}" if first else ""))
    alld = collections.Counter(spec(d.get("dispeller")) for d in disp.values())
    print(f"{sfx:5s} +{level[grp]!s:3s} {len(land):3d}  all dispels {dict(alld)}  " + "; ".join(out))
for lv in sorted({k[0] for k in agg}, key=str):
    n = len(agg[(lv, 'landings')])
    if n:
        print(f"key +{lv}: {n} landings; dispels of 1238801 in the 30 s after a landing: mean {statistics.mean(agg[(lv, 'dispels')]):.2f} "
              + ", ".join(f"{s} {statistics.mean(agg[(lv, s)]):.2f}" for s in ("Restoration", "Feral", "Brewmaster")))
