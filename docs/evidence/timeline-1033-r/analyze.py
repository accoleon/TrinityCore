#!/usr/bin/env python3
"""R1/R2 analysis of Debug.timeline.sample / Combat.timeline.deadly / Combat.death.died from bots-events.sqlite.
usage: analyze.py DB T_FROM_MS [T_TO_MS]   (event t, epoch ms)"""
import sqlite3, json, sys, statistics, collections
db, t0 = sys.argv[1], int(sys.argv[2]); t1 = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 62
con = sqlite3.connect(db)
q = lambda s: con.execute(s + "", (t0, t1)).fetchall()
samples = collections.defaultdict(list)
for t, p in q("select t,payload from event where type='sample' and feature='timeline' and t>=? and t<=? order by t"):
    j = json.loads(p); samples[j['member']].append((t, j))
H = 6000
errs = []; pairs = []
for m, ss in samples.items():
    ts = [t for t, _ in ss]
    for i, (t, j) in enumerate(ss):
        want = t + H
        best = min(range(i, len(ss)), key=lambda k: abs(ts[k] - want))
        if abs(ts[best] - want) > 600 or ts[best] < t + 4000:
            continue
        actual = ss[best][1]['hp_pct']
        proj = max(0.0, min(100.0, j['projected_pct']))
        errs.append(proj - actual); pairs.append((m, t, proj, actual, j['projected_pct']))
def pct(v, p):
    v = sorted(v); return v[min(len(v) - 1, int(round(p * (len(v) - 1))))]
print("samples", sum(len(v) for v in samples.values()), "pairs", len(errs))
if errs:
    a = [abs(e) for e in errs]
    print("abs error median %.1f  p90 %.1f  signed bias (projected - actual) mean %.1f median %.1f" % (statistics.median(a), pct(a, .9), statistics.mean(errs), statistics.median(errs)))
    live = [abs(proj - ac) for (m, t, proj, ac, raw), in [(x,) for x in pairs] if ac < 100 or proj < 100]
    if live:
        print("pairs with hp or projection below 100%%: %d  abs error median %.1f p90 %.1f" % (len(live), statistics.median(live), pct(live, .9)))
# deaths
names = {g: n for g, n in con.execute("select guid,name from bot")}
deaths = [(t, names.get(g)) for t, g in q("select t,guid from event where type='died' and feature='death' and t>=? and t<=?")]
dead = [(t, json.loads(p)['member'], p) for t, p in q("select t,payload from event where type='deadly' and feature='timeline' and t>=? and t<=?")]
print("deaths", len(deaths), "deadly events", len(dead))
hit = 0
for t, n in deaths:
    lead = [t - td for td, m, _ in dead if m == n and td <= t - 1000 and t - td < 10000]
    ok = bool(lead); hit += ok
    print("  death %s t=%d  deadly>=1s before: %s%s" % (n, t, ok, (" (earliest lead %.1fs, latest >=1s lead %.1fs)" % (max(lead) / 1000, min(lead) / 1000)) if ok else ""))
print("recall %d/%d" % (hit, len(deaths)))
# precision: deadly followed by actual hp < floor (10) or death within horizon
tp = 0
for td, m, _ in dead:
    low = any(td <= t <= td + H and j['hp_pct'] < 10 for t, j in samples.get(m, []))
    dd = any(n == m and td <= t <= td + H + 1000 for t, n in deaths)
    tp += (low or dd)
print("precision %d/%d (deadly event then hp<10%% or death within %d ms)" % (tp, len(dead), H))
for m, t, pr, ac, raw in pairs[:0]: print(m, t, pr, ac, raw)
