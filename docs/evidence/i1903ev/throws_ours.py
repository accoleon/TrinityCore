#!/usr/bin/env python3
"""Spoiled Supplies hits per throw instant, hits per member and channel: ours. usage: throws_ours.py DB[:RUN,...]"""
import collections, json, statistics as st, sys
import hoardlib as h
con, runs = h.connect(sys.argv[1])
perinst = collections.Counter(); permember = collections.Counter(); chan = []; living = []
for p in h.pulls(con, runs):
    hits = []
    for g in p["members"]:
        for t, x, y, _, d in h.rows(con, g, p["start"], p["end"] + 100, ["Combat.damage.taken"]):
            if d["spell"] == 1234734:
                hits.append(((t - p["start"]) / 1000, g, x, y, d))
    hits.sort(key=lambda r: r[0])
    cycles = collections.defaultdict(list)
    for r in hits:
        cycles[int((r[0] - 26) // 40)].append(r)
    for c, rs in sorted(cycles.items()):
        begin = 28.8 + 40 * c
        alive = sum(1 for g in p["members"] if not any(dg == g and at < begin for at, dg, _ in p["deaths"]))
        groups = []
        for r in rs:
            if groups and r[0] - groups[-1][0][0] < 0.15: groups[-1].append(r)
            else: groups.append([r])
        for gr in groups: perinst[(alive, len(gr))] += 1
        cnt = collections.Counter(p["members"][r[1]] for r in rs)
        chan.append((alive, len(rs), len(groups)))
        if c == 0: print(p["party"], p["id"], "alive", alive, "hits", len(rs), dict(cnt), [(round(gr[0][0], 1), [p["members"][r[1]] for r in gr]) for gr in groups])
print("hits per instant (alive, hits):", sorted(perinst.items()))
for a in range(1, 6):
    v = [c[1] for c in chan if c[0] == a]
    if v: print("alive", a, "channels", len(v), "hits median", st.median(v), "mean", round(st.mean(v), 2), "max", max(v))
