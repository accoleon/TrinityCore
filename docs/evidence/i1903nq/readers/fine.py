#!/usr/bin/env python3
"""fine.py PICKLE SPEC: trash 5 s windows by the creatures struck, in narrow classes: windows, damage a second, hits; reference log, other logs, ours."""
import sys, pickle, collections as C, statistics as S
D = pickle.load(open(sys.argv[1], 'rb')); BOSS = {241812, 244100, 246404}
CL = [(1,2),(3,4),(5,7),(8,9),(10,11),(12,13),(14,16),(17,99)]
def win(p):
    W = C.defaultdict(lambda: [set(), 0, False, 0])
    for x in p['d']:
        w = W[int(x[0] // 5)]; w[0].add(x[4]); w[1] += x[2]; w[2] |= x[5] in BOSS; w[3] += 1
    return [(len(w[0]), w[1] / 5000, w[3]) for w in W.values() if not w[2]]
for spec in sys.argv[2].split(','):
    G = {'ref': [], 'logs': [], 'ours': []}
    for r, X in D['ref'].items():
        if spec in X: G['ref' if r == '26968381' else 'logs'] += win(X[spec])
    for k, X in D['ours'].items():
        if spec in X and k[1] in ('aa', 'ab', 'ac', 'ba', 'bb', 'bc'): G['ours'] += win(X[spec])
    print('\n', spec)
    for lo, hi in CL:
        r = []
        for g in G:
            v = [x for x in G[g] if lo <= x[0] <= hi]
            r.append(f"{g} n={len(v):4d} share={len(v)/max(1,len(G[g]))*100:4.1f}% k/s={S.mean([x[1] for x in v]) if v else 0:6.0f} hits/s={S.mean([x[2] for x in v])/5 if v else 0:5.1f}")
        print(f"{lo:2d}-{hi:2d} | " + ' | '.join(r))
