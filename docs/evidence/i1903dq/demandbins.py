#!/usr/bin/env python3
"""The healer's effective healing against the damage the party takes, at equal demand, and what it did before each death.

Usage: demandbins.py DB[:RUN,..] ...   (window and sources as healsplit.py, which it imports)
Bins: 5 s windows of the in-combat time by health removed per second from the party (all members, after absorbs and avoidance);
per bin the healer's own effective healing per second, the lowest member's health at the window's end, deaths.
Deaths: per death before the first wipe, the last time the member was at 80 percent or more and the healer's states from there."""
import statistics, sys
from collections import Counter, defaultdict
import healsplit as H
cap = {}
def measure(t0, t1, hp, dead, combat, taken, heals, casts, pos, healer, members):
    cap["x"] = (t0, t1, hp, sorted(combat), sorted(taken), sorted(heals), sorted(casts), healer, members); return Counter()
H.measure = measure
EDGE = [0, 100e3, 200e3, 400e3, 600e3, 900e3, 1e12]
def bins(acc):
    t0, t1, hp, combat, taken, heals, casts, healer, members = cap["x"]
    import bisect
    for k in range(int((t1 - t0) / 5)):
        a, b = t0 + 5 * k, t0 + 5 * k + 5
        if bisect.bisect_right(combat, b) == bisect.bisect_left(combat, a): continue
        s = lambda ev: sum(x[1] for x in ev[bisect.bisect_left(ev, (a,)):bisect.bisect_left(ev, (b,))])
        r, h = s(taken) / 5, s(heals) / 5
        i = next(i for i in range(len(EDGE) - 1) if r < EDGE[i + 1])
        low = 100
        d = 0
        for m in members:
            v = [x for x in hp.get(m, []) if a <= x[0] < b]
            if v: low = min(low, min(x[1] for x in v)); d += any(x[1] <= 0 for x in v)
        acc[i].append((r, h, low, d))
def deaths(label, rows):
    t0, t1, hp, combat, taken, heals, casts, healer, members = cap["x"]
    for m in members:
        v = hp.get(m, []); prev = 100
        for i, (t, p) in enumerate(v):
            if p <= 0 and prev > 0:
                j = i - 1
                while j > 0 and v[j][1] < 80: j -= 1
                a = v[j][0]
                did = [f"{x[3]}@{x[0]-t:+.1f}" for x in casts if a - 1.4 <= x[0] <= t]
                rows.append((label, t, "healer" if m == healer else str(m), t - a, " ".join(did)))
            prev = p
P = []
for a in sys.argv[1:]:
    P += H.m.Ours(a).parties(24)
O, D = defaultdict(list), []
for p in P:
    H.ours(p); bins(O); deaths(p.suffix, D)
R = defaultdict(list); H.reference(); bins(R)
print("| removed/s | ref windows | ours windows | ref heal/s | ours heal/s | ref lowest % | ours lowest % | ref deaths | ours deaths |\n|---|---|---|---|---|---|---|---|---|")
md = lambda x: f"{statistics.mean(x):.0f}" if x else "-"
for i in range(len(EDGE) - 1):
    r, o = R[i], O[i]
    print(f"| {EDGE[i]/1e3:.0f}-{EDGE[i+1]/1e3:.0f}k | {len(r)} | {len(o)} | {md([x[1]/1e3 for x in r])}k | {md([x[1]/1e3 for x in o])}k | {md([x[2] for x in r])} | {md([x[2] for x in o])} | {sum(x[3] for x in r)} | {sum(x[3] for x in o)} |")
print(f"\ndeaths {len(D)}; seconds from 80 percent to death: median {statistics.median([d[3] for d in D]) if D else 0:.1f}; under 2.0 s: {sum(d[3] < 2 for d in D)}, 2-5 s: {sum(2 <= d[3] < 5 for d in D)}, 5 s and over: {sum(d[3] >= 5 for d in D)}\n")
for d in D: print(f"- {d[0]} t{d[1]:.1f} member {d[2]}: {d[3]:.1f} s from 80 percent; healer casts {d[4] or 'none'}")
