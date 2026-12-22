#!/usr/bin/env python3
"""costs.py FULLDB RUN: per level the deaths by phase (before the first boss, in its pulls, after it, Sentinel) and by the creature that killed and
the raid damage windows by driver."""
import sqlite3, sys, json, collections, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running": K.setdefault(d["instance_id"], (n[g][-2:], d["level"], t))
P = collections.defaultdict(lambda: collections.defaultdict(collections.Counter)); per = collections.defaultdict(lambda: collections.defaultdict(list)); W = collections.defaultdict(list)
for inst, (s, lv, t0) in K.items():
    E = c.execute("select name,opened_ms,coalesce(ended_ms,9e15) from encounter where run_id=? and instance_id=? order by opened_ms", (R, inst)).fetchall()
    G = ",".join(str(g) for g, x in n.items() if x[-2:] == s and x[:4] in ("Viad", "Kuko", "Tufl", "Tret", "Saed"))
    h = E[0][1] if E else 9e15; cnt = collections.Counter()
    for t, p in c.execute(f"select t,payload from event where guid in ({G}) and feature='death' and type='died' and t>=?", (t0,)):
        d = json.loads(p); k = d.get("killer") or d.get("killer_name") or "?"
        ph = next((x[0].replace("The ", "") for x in E if x[1] <= t <= x[2] + 500), None) or ("before Hoardmonger" if t < h else "after its first pull")
        P[lv][ph][k] += 1; cnt[ph] += 1
    for ph in ("before Hoardmonger", "Hoardmonger", "after its first pull", "Sentinel of Winter"): per[lv][ph].append(cnt[ph])
for lv in sorted(P):
    print(f"== +{lv}")
    for ph, k in P[lv].items(): print(f"  {ph}: {sum(k.values())} deaths, per party {per[lv].get(ph)}; {dict(k.most_common(7))}")
print("raid damage windows by driver and what:", collections.Counter((json.loads(p)["driver"], json.loads(p)["what"]) for p, in c.execute("select payload from event where run_id=? and type='cooldown_plan'", (R,))))
