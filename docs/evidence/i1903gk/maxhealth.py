#!/usr/bin/env python3
"""maxhealth.py: maximum health of each member at its deaths before The Hoardmonger against its own median, and every fall of 10% or more with the creature hit or aura beside it."""
import lib, collections, statistics as st
near = collections.Counter(); low = 0; n = 0
for s in lib.PARTIES:
    P = lib.Party(s); med = {g: st.median([m for *_, m in P.hp[g]]) for g in P.role}
    for t, g, p, x, y in P.deaths:
        if t >= P.hoard: continue
        n += 1; m = [z[3] for z in P.hp[g] if z[0] <= t][-1] / med[g]
        if m < .9: low += 1; print(f"{s} {t:.1f} {P.role[g]} maximum health at death {m:.0%} of its median")
    for g in P.role:
        v = P.hp[g]; c = collections.Counter()
        for a, b in zip(v, v[1:]):
            if b[3] < a[3] * .95 and b[0] - a[0] < 1.5 and b[3] < med[g] * .93:
                e = {(q["source"], lib.SP.get(q["spell"], q["spell"])) for t, q, *_ in P.taken[g] if abs(t - b[0]) < .15 and q["source_guid"].startswith("Crea")}
                for z in e or {("none", "")}: near[P.role[g], *z] += 1
print(f"{low} of {n} deaths under 90%"); print("beside a fall:", near.most_common(14))
