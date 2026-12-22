#!/usr/bin/env python3
"""The same table for our pulls, per living member and per cast-cycle. usage: ours_abilities.py DB[:RUN,...]"""
import collections, statistics as st, sys
import hoardlib as h
con, runs = h.connect(sys.argv[1])
by = collections.defaultdict(list)
for p in h.pulls(con, runs):
    for g, s in p["members"].items():
        for t, x, y, _, d in h.rows(con, g, p["start"], p["end"] + 100, ["Combat.damage.taken"]):
            if d["source_entry"] == h.BOSS: by[(d["spell"], d["kind"])].append((s, d))
for (sp, kind), v in sorted(by.items()):
    n = collections.Counter(s for s, _ in v)
    hit = [d for _, d in v if d["original"]]
    print(f"{h.ability(sp):18s}{kind:9s} n {len(v):5d} orig med {st.median([d['original'] for d in hit] or [0]) / 1e3:6.0f}k by spec " +
          ", ".join(f"{s} {c} ({st.median([d['original'] for q, d in v if q == s and d['original']] or [0]) / 1e3:.0f}k)" for s, c in n.items()))
