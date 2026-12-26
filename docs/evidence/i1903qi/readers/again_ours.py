#!/usr/bin/env python3
"""again_ours.py DB:RUN ... - ours: how often another caster within 3 s, and the same caster's next cast, picks the same member; auras at once on one member."""
import sys, collections
from surge import ours
T = collections.Counter()
for arg in sys.argv[1:]:
    for k in ours(arg):
        S = sorted(x for x in k['auras'] if x[3])
        for j, x in enumerate(S):
            T['casts'] += 1
            n = [b for b in S[:j] if x[0]-b[0] < 3 and b[3] != x[3]]
            if n: T['another caster within 3 s'] += 1; T['... same member'] += any(b[2] == x[2] for b in n)
            p = [b for b in S[:j] if b[3] == x[3]]
            if p: T['next of one caster'] += 1; T['... same'] += p[-1][2] == x[2]
            T['cast on a member that carries one'] += any(b[2] == x[2] and b[1] > x[0]+.03 for b in S[:j])
print(dict(T))
