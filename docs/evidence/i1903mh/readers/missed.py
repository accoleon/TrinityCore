#!/usr/bin/env python3
"""missed.py LOG.json OURS.json: creatures at a major cooldown's use against the creatures of a combat second, and the uses a larger fight followed: more
creature-seconds (n^0.6) in the 20 s from a start up to 25 s later than in the 20 s after the use."""
import sys, json, bisect, statistics as st, collections as C
from table import K, CDS, table, key
L = json.load(open(sys.argv[1])); O = json.load(open(sys.argv[2]))
def alive(r):
    ends = int(r['end']) + 60; a = [0] * (ends + 2)
    for f, l, d in r['life']:
        for t in range(max(0, int(f)), min(ends, int(l) + 1)): a[t] += 1
    return a
def run(name, rs):
    A = [alive(r) for r in rs]; sec = [x for a in A for x in a if x]
    print(f'\n{name}: creatures alive in a combat second, mean {st.mean(sec):.1f}, median {st.median(sec):.0f}; seconds with 1-2 creatures {sum(x <= 2 for x in sec) / len(sec):.2f}')
    T, f = table(rs); w = lambda a, t: sum(a[int(t) + k] ** .6 for k in range(20) if int(t) + k < len(a))
    tot = [0, 0, 0.0]
    for k in K:
        v = []
        for r, a in zip(rs, A):
            t1, _ = table([r])
            for u in t1.get(k, []):
                now = w(a, u['t']); best = max((w(a, u['t'] + d) * (1 - d / max(60, CDS.get(k[1], 60)) * .8), d) for d in range(0, 26, 1)); v.append((now, best[0], best[1], u['alive'], u['boss']))
        if v: print(f"{K[k]:22} n {len(v):4} creatures {st.mean(x[3] for x in v):4.1f}  worth {st.mean(x[0] for x in v):5.1f}  best within 25 s {st.mean(x[1] for x in v):5.1f}  ratio {sum(x[0] for x in v) / sum(x[1] for x in v):.2f}  uses a wait of 3 s or more would have raised by a quarter {sum(x[1] > 1.25 * x[0] and x[2] >= 3 for x in v) / len(v):.2f}")
run('log 26968381', L[:1]); run('other logs', L[1:]); run('ours +24', [r for r in O if r['level'] == 24 and r['run'][:2] in ('ks', 'ky')]); run('ours +20', [r for r in O if r['level'] == 20 and r['run'][:2] in ('ks', 'ky')])
