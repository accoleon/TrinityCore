#!/usr/bin/env python3
"""Reference Arms (actor 4) crit rate per ability, split by each buff on the event (the event's `buffs` field) and by
the target's debuffs where the page carries them: which aura moves Overpower / Slayer's Strike / Execute crit.
Usage: ref_crit.py [FROM_S TO_S]  (default 0 125)"""
import os, sys
from collections import Counter, defaultdict
sys.path[:0] = ["/home/accoleon/wowmidnight/docs/evidence/i1903-survival24"]
import wcl
T0, T1 = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (0.0, 125.0)
W = (int(wcl.FIGHT_START + T0 * 1000), int(wcl.FIGHT_START + T1 * 1000))
A, B = wcl.master()
ev, cov = wcl.events("DamageDone", "Friendlies", W)
ARMS = 4
ab = lambda s: "Melee" if s == 1 else B.get(s, str(s))
per = defaultdict(lambda: [0, 0]); split = defaultdict(lambda: defaultdict(lambda: [0, 0]))
for e in ev:
    if e.get("sourceID") != ARMS or e["type"] != "damage" or e.get("tick"):
        continue
    a = ab(e["abilityGameID"]); c = e.get("hitType") == 2
    per[a][0] += 1; per[a][1] += c
    for b in (e.get("buffs") or "").split("."):
        if b:
            split[a][int(b)][0] += 1; split[a][int(b)][1] += c
print(f"# reference Arms crit, {T0:.0f}-{T1:.0f} s (pages cover {cov})")
for a, (n, c) in sorted(per.items(), key=lambda x: -x[1][0]):
    if n < 8:
        continue
    print(f"{a:28s} n {n:4d} crit {c / n:.2f}")
    if a in ("Overpower", "Slayer's Strike", "Execute", "Perfected Guillotine", "Mortal Strike", "Cleave"):
        rows = []
        for b, (bn, bc) in split[a].items():
            if 3 <= bn <= n - 3:
                rest_n, rest_c = n - bn, c - bc
                rows.append((bc / bn - rest_c / rest_n, b, bn, bc / bn, rest_n, rest_c / rest_n))
        for d, b, bn, r1, rn, r0 in sorted(rows, reverse=True)[:6]:
            print(f"    with {b:8d} {ab(b):30s} n {bn:3d} crit {r1:.2f} | without n {rn:3d} crit {r0:.2f}")
