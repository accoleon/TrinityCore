#!/usr/bin/env python3
"""flurry.py PICKLE: Nimble Flurry 459497 beside its sources: per Unseen Blade, Coup de Grace strike and auto attack the quotient of a copy and the source hit,
the copies, and the share of the copies' damage by source."""
import sys, pickle, collections as C, statistics as S, bisect
D = pickle.load(open(sys.argv[1], 'rb')); spec = 'Rogue-Subtlety'; SRC = {441144:'Unseen Blade', 462241:'Coup 1', 462242:'Coup 2', 462243:'Coup 3', 462244:'Coup bonus 1', 462247:'Coup bonus 2', 462248:'Coup bonus 3', 0:'swing'}
def go(ps):
    q = C.defaultdict(list); n = C.defaultdict(list); share = C.Counter(); un = 0; per = C.defaultdict(list); tot = 0; alls=0
    for p in ps:
        d = sorted(p['d']); nf = [x for x in d if x[1] == 459497]; src = [x for x in d if x[1] in SRC]; ts = [x[0] for x in src]
        used = C.defaultdict(list)
        for x in nf:
            c = src[bisect.bisect_left(ts, x[0] - .06):bisect.bisect_right(ts, x[0] + .06)]; tot += x[2]
            c = [s for s in c if s[4] != x[4] and s[2]]
            if not c: un += x[2]; continue
            b = min(c, key=lambda s: (abs(s[0] - x[0]) > .02, abs(__import__('math').log(max(1,x[2]) / s[2] / .55))))
            used[id(b)].append(x[2] / b[2]); share[SRC[b[1]]] += x[2]
        for s in src:
            u = used.get(id(s), [])
            if u:
                q[(SRC[s[1]], s[3])] += u; n[SRC[s[1]]].append(len(u))
    return q, n, share, un, tot
R = {g: go(ps) for g, ps in (('logs', [X[spec] for r, X in D['ref'].items() if spec in X]), ('ours', [X[spec] for k, X in D['ours'].items() if k[0] == 3 and spec in X]))}
for g, (q, n, sh, un, tot) in R.items():
    print(g, f'unmatched {un/tot*100:.0f}%', {k: f'{v/tot*100:.0f}%' for k, v in sh.most_common()})
    for k in sorted(q, key=str): print('  ', k, f"quotient median {S.median(q[k]):.3f} quartiles {[round(x,2) for x in S.quantiles(q[k], n=4)] if len(q[k])>3 else ''} n {len(q[k])}")
    print('   copies a source hit', {k: round(S.mean(v), 2) for k, v in n.items()})
