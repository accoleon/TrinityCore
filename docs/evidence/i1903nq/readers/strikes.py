#!/usr/bin/env python3
"""strikes.py PICKLE SPEC SPELLS: one line a spell and class of targets struck by the same volley (same spell within 60 ms): volleys, targets, noncritical hit
median/mean of the largest and of the rest, critical share; reference, other logs, ours; trash and bosses apart by the class 1."""
import sys, pickle, collections as C, statistics as S
D = pickle.load(open(sys.argv[1], 'rb')); spec = sys.argv[2]; SP = [int(x) for x in sys.argv[3].split(',')]
def vol(p, sp):
    h = sorted(x for x in p['d'] if x[1] == sp and not x[7]); out = []; cur = []
    for x in h:
        if cur and x[0] - cur[-1][0] > .06: out.append(cur); cur = []
        cur.append(x)
    return out + ([cur] if cur else [])
bk = lambda n: '1' if n == 1 else '2' if n == 2 else '3-4' if n < 5 else '5-6' if n < 7 else '7-8' if n < 9 else '9-12' if n < 13 else '13+'
for sp in SP:
    print('\n', sp, D['names'].get(sp))
    R = {}
    for g, src in (('ref', [D['ref']['26968381'].get(spec)]), ('logs', [X[spec] for r, X in D['ref'].items() if spec in X and r != '26968381']), ('ours', [X[spec] for k, X in D['ours'].items() if spec in X and k[0] == 3])):
        for p in src:
            if not p: continue
            for v in vol(p, sp):
                r = R.setdefault(bk(len(v)), {}).setdefault(g, [0, 0, [], [], 0, 0, 0]); nc = sorted([x[2] for x in v if not x[3] and not x[6]], reverse=True)
                r[0] += 1; r[1] += len(v); r[2] += nc; r[4] += sum(x[3] for x in v); r[5] += sum(x[2] for x in v)
    for b in ('1', '2', '3-4', '5-6', '7-8', '9-12', '13+'):
        if b in R: print(f"{b:5s}", ' | '.join(f"{g} v={r[0]:4d} hit med {S.median(r[2])/1000 if r[2] else 0:6.1f} mean {S.mean(r[2])/1000 if r[2] else 0:6.1f} crit {r[4]/r[1]*100:4.1f}% per volley {r[5]/r[0]/1000:7.0f}" for g, r in R[b].items()))
