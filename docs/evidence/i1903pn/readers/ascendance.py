#!/usr/bin/env python3
"""ascendance.py: `lib.py` of this set on the path; creatures round each Ascendance on trash, and whether its victim passes `boss_fight`."""
from lib import *
s = 'Shaman-Elemental'
for g0 in ('logs', 'ours'):
    H = []
    for g, r, X in srcs():
        if g != g0 or s not in X: continue
        P = pack(X); last = -99
        for t, k in X[s]['c']:
            if k != 114050 or t - last < 5: continue
            last = t
            if any(x[5] in BOSS and abs(x[0] - t) < 5 for x in X[s]['d']): continue
            H.append(max(len(P.get(int((t + d) // 5), ())) for d in (0, 5)))
    print(g0, 'Ascendance on trash', len(H), 'pack sizes', sorted(H), 'below 5:', sum(h < 5 for h in H))
