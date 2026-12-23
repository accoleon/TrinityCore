#!/usr/bin/env python3
"""poison.py PICKLE: share of each source's isolated hits (no other source on that target within 80 ms) with an Instant Poison 315585 on the same target within 60 ms."""
import sys, pickle, collections as C
D = pickle.load(open(sys.argv[1], 'rb')); s = 'Rogue-Subtlety'; N = D['names']; R = {}
for g, ps in (('logs', [X[s] for r, X in D['ref'].items() if s in X]), ('ours', [X[s] for k, X in D['ours'].items() if k[0] == 3 and s in X])):
    A = C.Counter(); B = C.Counter()
    for p in ps:
        T = C.defaultdict(list)
        for x in p['d']: T[x[4]].append((x[0], x[1], x[7]))
        for v in T.values():
            v.sort(); pz = [x[0] for x in v if x[1] == 315585]; h = [x for x in v if x[1] != 315585 and not x[2]]
            for i, x in enumerate(h):
                if (i and x[0] - h[i-1][0] < .08) or (i + 1 < len(h) and h[i+1][0] - x[0] < .08): continue
                A[x[1]] += 1; B[x[1]] += any(-.005 <= t - x[0] < .06 for t in pz)
    R[g] = (A, B)
for i, n in sorted(R['ours'][0].items(), key=lambda x: -x[1])[:34]:
    f = lambda g: f"{R[g][1][i]/max(1,R[g][0][i])*100:3.0f}% of {R[g][0][i]:5d}"
    print(f"{i:8d} {str(N.get(i))[:24]:24s} logs {f('logs')}  ours {f('ours')}")
