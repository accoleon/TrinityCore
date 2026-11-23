#!/usr/bin/env python3
"""Item 1122: per-bot damage.done vs metrics.bot dealt, per-pull rates, row volume.
usage: analyze.py <events.sqlite> <t0_ms>"""
import sqlite3, json, sys, statistics as st
from collections import defaultdict
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
T0 = int(sys.argv[2])
bots = {g: (n, c) for g, n, c in db.execute("select guid,name,class from bot where guid>=93 and guid<=117")}
role = lambda n: "tank" if n.startswith("Sfkwar") else "healer" if n.startswith("Sfkpri") else "dps"
grp = {}
for g, p in db.execute("select guid,payload from event where subsystem='Group' and feature='run' and type='enter' and t>?", (T0,)):
    j = json.loads(p)
    if j.get("what") == "member": grp[g] = j["group"]
rows = defaultdict(list)  # (feature,type) -> [(t,guid,payload)]
for t, g, s, f, ty, p in db.execute("select t,guid,subsystem,feature,type,payload from event where t>? and subsystem in ('Combat','Group')", (T0,)):
    rows[(s, f, ty)].append((t, g, json.loads(p)))
dd = rows[("Combat", "damage", "done")]
print("## per bot: sum(Combat.damage.done amount) vs Combat.metrics.bot dealt")
metrics = {g: p for t, g, p in rows[("Combat", "metrics", "bot")]}
tot = defaultdict(int); selfd = defaultdict(int); pet = defaultdict(int); n = defaultdict(int)
for t, g, p in dd:
    tot[g] += p["amount"]; n[g] += 1
    (pet if "source" in p else selfd)[g] += p["amount"]
print("| bot | group | role | rows | damage.done sum | of which pet/guardian | metrics dealt | sum vs dealt % | (sum - pet) vs dealt % |")
print("|---|---|---|---|---|---|---|---|---|")
for g in sorted(bots):
    nm = bots[g][0]; m = metrics.get(g, {}).get("dealt")
    d1 = "n/a" if not m else f"{(tot[g]-m)/m*100:+.2f}"
    d2 = "n/a" if not m else f"{(selfd[g]-m)/m*100:+.2f}"
    print(f"| {nm} | {grp.get(g,'')[-2:]} | {role(nm)} | {n[g]} | {tot[g]} | {pet[g]} | {m} | {d1} | {d2} |")
# pull windows
print("\n## pull windows")
pulls = defaultdict(list)
for t, g, p in rows[("Group", "pull", "pull")]:
    if p.get("result") == "pulling": pulls[p["group"]].append(t)
kills = defaultdict(list)
for t, g, p in rows[("Group", "pull", "kill")]: kills[p["group"]].append(t)
members = defaultdict(set)
for g, gr in grp.items(): members[gr].add(g)
dt = rows[("Combat", "damage", "taken")]; hd = rows[("Combat", "heal", "done")]
GAP = 15000
per = defaultdict(lambda: defaultdict(list))  # role -> metric -> list of per bot-pull values
pull_rows = []
for gr, ts in sorted(pulls.items()):
    ts = sorted(ts)
    for i, t0 in enumerate(ts):
        nxt = ts[i + 1] if i + 1 < len(ts) else 10**18
        ev = sorted([r[0] for r in dd + dt if r[1] in members[gr] and t0 <= r[0] < nxt])
        ks = [k for k in kills[gr] if t0 <= k < nxt]
        if not ev and not ks: continue
        end = t0; 
        for e in ev:
            if e - end <= GAP: end = max(end, e)
            else: break
        if ks and max(ks) - end <= GAP: end = max(end, max(ks))
        secs = max((end - t0) / 1000, 1.0)
        pull_rows.append((gr, i + 1, t0, end, secs, len(ks)))
        for g in members[gr]:
            nm = bots[g][0]
            dmg = sum(p["amount"] for t, gg, p in dd if gg == g and t0 <= t <= end)
            heal = sum(p["effective"] for t, gg, p in hd if gg == g and t0 <= t <= end and p["effective"] > 0)
            tk = sum(p["health_removed"] for t, gg, p in dt if gg == g and t0 <= t <= end)
            per[role(nm)]["dps"].append(dmg / secs); per[role(nm)]["hps"].append(heal / secs); per[role(nm)]["dtps"].append(tk / secs)
            print(f"{gr[-2:]},{i+1},{nm},{role(nm)},{secs:.1f},{dmg/secs:.1f},{heal/secs:.1f},{tk/secs:.1f}", file=open("per-bot-per-pull.csv", "a"))
print(f"windows: {len(pull_rows)}; per party:")
c = defaultdict(int)
for r in pull_rows: c[r[0]] += 1
for g, k in sorted(c.items()): print(f"  {g[-2:]}: {k} pulls, {sum(1 for r in pull_rows if r[0]==g and r[5])} with a kill, median window {st.median(r[4] for r in pull_rows if r[0]==g):.1f}s")
print("\n| role | metric | n bot-pulls | median | mean | p90 |")
print("|---|---|---|---|---|---|")
for r in ("tank", "healer", "dps"):
    for m in ("dps", "hps", "dtps"):
        v = sorted(per[r][m]);
        if v: print(f"| {r} | {m} | {len(v)} | {st.median(v):.1f} | {st.mean(v):.1f} | {v[int(len(v)*0.9)-1] if len(v)>1 else v[0]:.1f} |")
# volume
print("\n## Combat.damage.done rows per minute per role")
dur = defaultdict(lambda: [10**18, 0])
for gr, ms in members.items():
    es = [r[0] for r in dd + dt if r[1] in ms]
    if es: dur[gr] = [min(es), max(es)]
mins = {gr: (b - a) / 60000 for gr, (a, b) in dur.items()}
print("| role | rows | bot-minutes | rows/min per bot | rows per party-minute (whole role of one party) |")
print("|---|---|---|---|---|")
for r in ("tank", "healer", "dps"):
    nr = sum(n[g] for g in bots if role(bots[g][0]) == r)
    bm = sum(mins.get(grp.get(g), 0) for g in bots if role(bots[g][0]) == r)
    wm = sum(mins.values())
    print(f"| {r} | {nr} | {bm:.1f} | {nr/bm:.1f} | {nr/wm:.1f} |" if bm else f"| {r} | {nr} | 0 |")
