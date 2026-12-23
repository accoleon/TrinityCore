#!/usr/bin/env python3
"""strat.py PICKLE SPEC LO HI [boss]: 5 s windows with LO..HI creatures struck, ours weighed to the logs' distribution over the exact count: k/s, hits a second,
casts a minute and critical share of each ability (pets under their entry's owner), ranked by what ours lacks."""
import sys, pickle, collections as C
D = pickle.load(open(sys.argv[1], 'rb')); spec = sys.argv[2]; lo, hi = int(sys.argv[3]), int(sys.argv[4]); BOSS = {241812, 244100, 246404}; onb = len(sys.argv) > 5
N = D['names']
def wins(p):
    W = C.defaultdict(list); K = C.defaultdict(set)
    for x in p['d']: W[int(x[0] // 5)].append(x)
    for t, s in p['c']: K[int(t // 5)].add((s, round(t * 2)))
    o = []
    for k, v in W.items():
        n = len({x[4] for x in v})
        if lo <= n <= hi and any(x[5] in BOSS for x in v) == onb: o.append((n, v, [s for s, _ in K.get(k, ())]))
    return o
S = {'ref': wins(D['ref']['26968381'][spec]) if spec in D['ref']['26968381'] else [], 'logs': [w for r, X in D['ref'].items() if spec in X for w in wins(X[spec])], 'ours': [w for k, X in D['ours'].items() if k[0] == 3 and spec in X for w in wins(X[spec])]}
dist = C.Counter(w[0] for w in S['logs']); T = sum(dist.values()); R = {}
for g, ws in S.items():
    c = C.Counter(w[0] for w in ws); r = C.defaultdict(lambda: [0, 0, 0, 0]); tot = 0
    norm = sum(dist[n] for n in c)
    for n, v, cs in ws:
        q = dist[n] / norm / c[n]
        for x in v:
            y = r[('pet ' if x[7] else '') + str(x[1])]; y[0] += q * x[2] / 5000; y[1] += q / 5; y[2] += q / 5 * x[3]; tot += q * x[2] / 5000
        for s in cs: r[str(s)][3] += q * 12
    R[g] = (r, tot, len(ws)); print(g, len(ws), 'windows', f'{tot:.0f} k/s')
ks = set().union(*[set(r[0]) for r in R.values()])
f = lambda g, k: R[g][0].get(k, [0, 0, 0, 0])
for k in sorted(ks, key=lambda k: f('ours', k)[0] - f('logs', k)[0]):
    if max(f(g, k)[0] for g in R) < tot * .008 and max(f(g, k)[3] for g in R) < 2: continue
    i = k.split()[-1]; print(f"{k:12s} {(N.get(int(i)) or '')[:26]:26s} k/s " + ' '.join(f"{f(g,k)[0]:6.1f}" for g in R) + f" d {f('ours',k)[0]-f('logs',k)[0]:+6.1f} | hits/s " + ' '.join(f"{f(g,k)[1]:5.2f}" for g in R) + ' | mean hit ' + ' '.join(f"{f(g,k)[0]/f(g,k)[1] if f(g,k)[1] else 0:6.1f}" for g in R) + ' | crit ' + ' '.join(f"{f(g,k)[2]/f(g,k)[1]*100 if f(g,k)[1] else 0:3.0f}" for g in R) + ' | casts/min ' + ' '.join(f"{f(g,k)[3]:4.1f}" for g in R))
