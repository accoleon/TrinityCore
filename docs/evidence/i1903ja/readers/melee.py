"""Swings of every creature: interval, share late, swings a second in its fight, size before armor over the retail base swing (../../i1903ee/tools/retail_base.py), enraged swings; health and running speed.
Usage: melee.py RETAIL.json OURS.json [LEVEL_OF_OURS]"""
import collections as C, json, math, statistics as st, sys
sys.argv, A = sys.argv[:1], sys.argv[1:]; import casts_lib as L
R, O = (json.load(open(f)) for f in A[:2]); only = int(A[2]) if len(A) > 2 else None
MODS = 1.9392999410629272 * 1.621000051498413; DPS = 6855.703125 * MODS
lvl = lambda k: 1 + round((1.07 ** (min(k, 10) - 1) * 1.1 ** max(k - 10, 0) - 1) * 100) / 100
fort = lambda k: 1.2 if k in (8, 9) or k >= 10 else 1.
MOD = {241808: 5, 241809: 1.5, 241813: 3, 241814: 3, 241816: 3, 245752: 3, 241869: 7, 241872: 4, 241874: 2, 241876: 3, 241911: 3, 245139: 2.5, 245143: 3, 245146: 3.5, 245190: 3, 245855: 5, 245148: 2.5}
q = lambda v, p: sorted(v)[int(round(p * (len(v) - 1)))]
def aura(s):
    m = 1.
    for a in (s or '').split(','):
        if ':' in a: m *= 1 + float(a.split(':')[1]) / 100
    return m
def collect(D, ours):
    gap, rate, size, landed, sec, away = (C.defaultdict(list) for _ in range(6))
    for x in D['units']:
        e = x['entry']
        if e not in MOD or x['level'] < 10 or (ours and only and x['level'] != only): continue
        tank = D['runs'][x['run']]['tank']; base = MOD[e] * 2 * DPS * lvl(x['level']) * fort(x['level'])
        for lo, hi in L.life(x):
            s = sorted((h for h in x['hits'] if h[1] in ((1311572,) if e == 245148 else (1,)) and lo <= h[0] <= hi), key=lambda h: h[0])
            if hi - lo > 6: rate[e].append(len(s)); sec[e].append(hi - lo)
            busy = [(c[0], c[0] + 6) for c in x['casts']]
            for a, b in zip(s, s[1:]):
                d = b[0] - a[0]
                if .05 < d < 12: gap[e].append(d)
            for h in s:
                away[e].append(h[3] != tank)
                full = (h[10] + (h[4] or 0)) / (1 - (h[8] or 0) / 100) / aura(h[9]) if ours else h[4]
                if ours and h[7] == 0: full = 0
                if full and (not ours or h[7]): size[e].append(full / base)
                landed[e].append(bool(full) if not ours else bool(h[7]))
    return gap, rate, size, landed, sec, away
A_, B_ = collect(R, False), collect(O, True)
print('| creature | value | retail | ours | ours/retail |\n|---|---|---|---|---|')
for e in MOD:
    g = [X[0][e] for X in (A_, B_)]
    if not g[0] or not g[1]: print('|', L.NAME[e], '| swings |', len(g[0]), '|', len(g[1]), '| |'); continue
    f = lambda v: f'{q(v,.5):.2f} ({q(v,.1):.2f}-{q(v,.9):.2f}) n{len(v)}'
    print(f'| {L.NAME[e]} | swing interval, s | {f(g[0])} | {f(g[1])} | {q(g[1],.5)/q(g[0],.5):.2f} |')
    late = [sum(a > 2.3 for a in v) / len(v) for v in g]; fast = [sum(a < 1.7 for a in v) / len(v) for v in g]
    print(f'| {L.NAME[e]} | intervals over 2.3 s / under 1.7 s | {late[0]:.2f} / {fast[0]:.2f} | {late[1]:.2f} / {fast[1]:.2f} | |')
    r = [sum(X[1][e]) / sum(X[4][e]) for X in (A_, B_)]; print(f'| {L.NAME[e]} | swings a second in its fight (over 6 s) | {r[0]:.3f} in {sum(A_[4][e]):.0f} s | {r[1]:.3f} in {sum(B_[4][e]):.0f} s | {r[1]/r[0]:.2f} |')
    print(f'| {L.NAME[e]} | landed share; share at another than the tank | {st.mean(A_[3][e]):.2f}; {st.mean(A_[5][e]):.2f} | {st.mean(B_[3][e]):.2f}; {st.mean(B_[5][e]):.2f} | |')
    h = [C.Counter(round(a * 10) / 10 for a in X[2][e]) for X in (A_, B_)]
    f = lambda c: ' '.join(f'{k}:{100*v/sum(c.values()):.0f}%' for k, v in sorted(c.items()) if v / sum(c.values()) >= .03)
    print(f'| {L.NAME[e]} | size over the base swing | {f(h[0])} n{sum(h[0].values())} | {f(h[1])} n{sum(h[1].values())} | |')
