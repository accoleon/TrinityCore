#!/usr/bin/env python3
"""boss.py PICKLE: each boss fight (first to last hit of a player on the boss) by dealer: k/s in all, on the boss, on others; seconds the boss is struck, idle seconds
(no cast, 1.5 s past the last), casts a minute, boss damage a cast; share of the time under Heroism, potion, burst cooldown and trinket and the damage a second in them."""
import sys, pickle, collections as C, statistics as S, bisect
D = pickle.load(open(sys.argv[1], 'rb')); BOSS = {241812: 'Hoardmonger', 244100: 'Sentinel', 246404: 'Nalorakk'}; full = len(sys.argv) > 2
SP = ['Rogue-Subtlety', 'Warrior-Arms', 'Shaman-Elemental', 'DeathKnight-Blood', 'Paladin-Holy']
BUR = {'Rogue-Subtlety': (121471, 16), 'Warrior-Arms': (107574, 20), 'Shaman-Elemental': (1219480, 18), 'DeathKnight-Blood': (49028, 14), 'Paladin-Holy': (31884, 20)}
AURA = {'heroism': {2825, 32182, 80353, 390386}, 'potion': {1236994, 1236616, 1295132}}
def pulls(X, b):
    ts = sorted(x[0] for s in X.values() for x in s['d'] if x[5] == b and x[2]); out = []
    for t in ts:
        if out and t - out[-1][1] < 25: out[-1][1] = t
        else: out.append([t, t])
    return [(a, z) for a, z in out if z - a > 60]
def spans(p, ids, ours, end):
    o = []; on = None
    for t, w, s, _ in sorted(p['a']):
        if s not in ids: continue
        if w in ('apply', 'applybuff', 'applydebuff'): on = t if on is None else on
        elif w in ('remove', 'removebuff') and on is not None: o.append((on, t)); on = None
    if on is not None: o.append((on, min(on + 40, end)))
    return o
def rows(X, side):
    r = []
    for b in BOSS:
        for a, z in pulls(X, b):
            T = z - a
            for s in SP:
                if s not in X: continue
                p = X[s]; d = [x for x in p['d'] if a <= x[0] <= z]; 
                c = []
                for t, i in sorted(p['c']):
                    if a <= t <= z and (not c or t - c[-1] > .6): c.append(t)
                g = [y - x for x, y in zip([a] + c, c + [z])]; idle = sum(max(0, k - 1.5) for k in g)
                on = sum(x[2] for x in d if x[5] == b); al = sum(x[2] for x in d)
                e = dict(boss=b, spec=s, T=T, all=al / T / 1e3, on=on / T / 1e3, idle=idle / T * 100, cpm=len(c) / T * 60, seen=len({int(x[0]) for x in d if x[5] == b and x[1] in (0,)}) / T, t0=a)
                for n, sp in (('heroism', spans(p, AURA['heroism'], 0, z)), ('potion', spans(p, AURA['potion'], 0, z)), ('burst', [(t, t + BUR[s][1]) for t, i in p['c'] if i == BUR[s][0]])):
                    f = lambda t: any(u <= t < v for u, v in sp); k = sum(f(a + i) for i in range(int(T))); dd = sum(x[2] for x in d if x[5] == b and f(x[0]))
                    e[n] = k / T * 100; e[n + '_k'] = dd / k / 1e3 if k else 0
                r.append(e)
    return r
G = {'ref': rows(D['ref']['26968381'], 0), 'logs': [e for r, X in D['ref'].items() for e in rows(X, 0)], '+20': [e for k, X in D['ours'].items() if k[0] == 3 and k[1] in ('aa', 'ab', 'ac') for e in rows(X, 1)], '+24': [e for k, X in D['ours'].items() if k[1] in ('ba', 'bb', 'bc') and k[0] == 3 for e in rows(X, 1)]}
for s in SP:
    for b in BOSS:
        for g in G:
            v = [e for e in G[g] if e['spec'] == s and e['boss'] == b]
            if v: print(f"{s:18s} {BOSS[b]:12s} {g:5s} n={len(v)} T {S.mean(e['T'] for e in v):4.0f} | k/s all {S.mean(e['all'] for e in v):5.0f} boss {S.mean(e['on'] for e in v):5.0f} | idle {S.mean(e['idle'] for e in v):4.1f}% casts/min {S.mean(e['cpm'] for e in v):4.1f} boss k a cast {S.mean(e['on']/e['cpm']*60 for e in v):5.0f} | " + ' '.join(f"{n} {S.mean(e[n] for e in v):4.1f}% at {S.mean([e[n+'_k'] for e in v if e[n+'_k']] or [0]):4.0f}k" for n in ('heroism', 'potion', 'burst')))
