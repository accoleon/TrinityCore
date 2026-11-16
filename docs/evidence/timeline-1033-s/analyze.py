#!/usr/bin/env python3
"""R1/R2 analysis of Debug.timeline.sample / Combat.timeline.deadly / Combat.death.died from bots-events.sqlite.
usage: analyze.py DB LABEL:T_FROM_MS:T_TO_MS [LABEL:...]   (event t, epoch ms)
R1: a sample at t is paired with the member's real HP at t+6000 (the sample nearest it, within 600 ms); a member that died in
(t, t+6000] with no live sample at or after the death counts as actual 0% (it is not dropped). Per label: pairs, median abs error,
p90, signed bias (projected - actual). R2: every death and a Combat.timeline.deadly for it >= 1 s before, recall and precision."""
import sqlite3, json, sys, statistics, collections
db = sys.argv[1]; stages = [(a.split(':')[0], int(a.split(':')[1]), int(a.split(':')[2])) for a in sys.argv[2:]]
con = sqlite3.connect(db)
names = {g: n for g, n in con.execute("select guid,name from bot")}
H = 6000
def pct(v, p):
    v = sorted(v); return v[min(len(v) - 1, int(round(p * (len(v) - 1))))]
for label, t0, t1 in stages:
    q = lambda s: con.execute(s, (t0, t1)).fetchall()
    samples = collections.defaultdict(list)
    for t, p in q("select t,payload from event where type='sample' and feature='timeline' and t>=? and t<=? order by t"):
        j = json.loads(p); samples[j['member']].append((t, j))
    deaths = [(t, names.get(g)) for t, g in q("select t,guid from event where type='died' and feature='death' and t>=? and t<=?")]
    errs = []; live = []; dead_pairs = 0
    for m, ss in samples.items():
        ts = [t for t, _ in ss]
        mdeaths = [td for td, n in deaths if n == m]
        for i, (t, j) in enumerate(ss):
            want = t + H
            proj = max(0.0, min(100.0, j['projected_pct']))
            died = [td for td in mdeaths if t < td <= want]
            best = min(range(i, len(ss)), key=lambda k: abs(ts[k] - want))
            near = abs(ts[best] - want) <= 600 and ts[best] >= t + 4000
            if died and not (near and ts[best] > died[0] and ss[best][1]['hp_pct'] > 0):
                actual = 0.0; dead_pairs += 1
            elif near:
                actual = ss[best][1]['hp_pct']
            else:
                continue
            errs.append(proj - actual); live.append((proj, actual))
    print("== %s: samples %d pairs %d (death-as-0 pairs %d)" % (label, sum(len(v) for v in samples.values()), len(errs), dead_pairs))
    if errs:
        a = [abs(e) for e in errs]
        print("   abs error median %.1f  p90 %.1f  signed bias (projected - actual) mean %.1f median %.1f" % (statistics.median(a), pct(a, .9), statistics.mean(errs), statistics.median(errs)))
    lv = [abs(p - a) for p, a in live if p < 99.5 or a < 99.5]
    if lv:
        print("   pairs with the projection or the actual below 100%%: %d  abs error median %.1f p90 %.1f  signed bias %.1f" % (len(lv), statistics.median(lv), pct(lv, .9), statistics.mean([p - a for p, a in live if p < 99.5 or a < 99.5])))
    dead = [(t, json.loads(p)['member']) for t, p in q("select t,payload from event where type='deadly' and feature='timeline' and t>=? and t<=?")]
    hit = 0
    for t, n in deaths:
        lead = [t - td for td, m in dead if m == n and td <= t - 1000 and t - td < 10000]
        ok = bool(lead); hit += ok
        last6 = [x for x, _ in samples.get(n, []) if t - 6000 <= x < t]
        print("   death %s t=%d  deadly>=1s before: %s%s  samples in last 6 s: %d" % (n, t, ok, (" (earliest lead %.1fs, latest >=1s lead %.1fs)" % (max(lead) / 1000, min(lead) / 1000)) if ok else "", len(last6)))
    print("   recall %d/%d" % (hit, len(deaths)))
    tp = 0
    for td, m in dead:
        low = any(td <= t <= td + H and j['hp_pct'] < 10 for t, j in samples.get(m, []))
        dd = any(n == m and td <= t <= td + H + 1000 for t, n in deaths)
        tp += (low or dd)
    print("   precision %d/%d (deadly event then hp<10%% or death within %d ms)" % (tp, len(dead), H))
