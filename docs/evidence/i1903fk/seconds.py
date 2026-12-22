#!/usr/bin/env python3
"""Seconds each carried pack costs in The Hoardmonger's fight (project.py's fight, the boss struck, damage n^0.5) against killing it alone before (walk and gather not counted). Usage: seconds.py"""
import project as P
def alone(pack, d1):
    c = sorted(P.HP[q] for q, n in pack.items() for _ in range(n)); t = 0.0
    while c:
        d = d1 * len(c) ** .5 * .5; c = [x - d * .75 / len(c) for x in c]; c[-1] -= d * .25; c = sorted(x for x in c if x > 0); t += .5
    return t
for lvl in (20, 21, 22, 23, 24):
    d1 = .97e6 * 1.1 ** (24 - lvl); base = P.fight({}, d1, .5, .25, False)[1]
    print(f"+{lvl} boss alone {base:.0f} s | " + " | ".join(f"{n}: carried +{P.fight(P.SETS[n], d1, .5, .25, False)[1]-base:.0f}, alone {alone(P.SETS[n], d1):.0f}, saved {alone(P.SETS[n], d1)-P.fight(P.SETS[n], d1, .5, .25, False)[1]+base:.0f}"
          for n in ("14", "13", "13+14", "13 (its +3)", "13 (its +3)+14")))
