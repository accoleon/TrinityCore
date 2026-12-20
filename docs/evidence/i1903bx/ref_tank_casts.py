#!/usr/bin/env python3
"""The reference Brewmaster's casts (Rq8vjW6TXLaMwYPA#1) in a fight-time window, from the Warcraft Logs cache.

Usage: ref_tank_casts.py FROM_S TO_S [--player ID]   (ID 1 = Brewmaster)
Prints each cast (fight s, spell), the per-spell counts and rate, GCD casts per second.
"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "survival24"))
import wcl
from collections import Counter
T0, T1 = float(sys.argv[1]), float(sys.argv[2])
PID = int(sys.argv[sys.argv.index("--player") + 1]) if "--player" in sys.argv else 1
W = (int(wcl.FIGHT_START + T0 * 1000), int(wcl.FIGHT_START + T1 * 1000))
A, B = wcl.master()
ev, cov = wcl.events("Casts", None, W, extra_ok=True)
c = Counter()
seq = []
for e in ev:
    if e.get("sourceID") != PID or e["type"] != "cast":
        continue
    s = e["abilityGameID"]
    c[s] += 1
    seq.append((wcl.fight_s(e["timestamp"]), s))
print(f"# player {PID} casts {T0:.0f}-{T1:.0f} s (covered {cov})")
print(" ".join(f"{t:.1f}:{B.get(s, s)}" for t, s in seq))
for s, n in c.most_common():
    print(f"{s:>8} {B.get(s, s):32} {n:3}  {n / (T1 - T0):.2f}/s")
