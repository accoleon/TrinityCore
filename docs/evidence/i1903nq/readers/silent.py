#!/usr/bin/env python3
"""silent.py PICKLE: Subtlety's silences over 2.5 s at the bosses with the auto attack running: seconds by the state of its cooldowns (from its own casts) and stored rows."""
import sys, collections as C, statistics as S, boss_lib as B
D = B.D; s = 'Rogue-Subtlety'; N = D['names']
for g, src in (('logs', [X for r, X in D['ref'].items() if s in X]), ('+20', [X for k, X in D['ours'].items() if k[0] == 3 and k[1] in ('aa', 'ab', 'ac')])):
    R = C.Counter(); T = 0; ex = []
    for X in src:
        p = X[s]; al = sorted(p['c']); last = lambda i, t: max([u for u, j in al if j == i and u <= t] or [-99])
        for b in B.BOSS:
            for a, z in B.pulls(X, b):
                T += z - a; c = [t for t, i in al if a <= t <= z]; sw = [x[0] for x in p['d'] if x[1] == 0 and x[5] == b and a <= x[0] <= z]
                for x, y in zip(c, c[1:]):
                    if y - x < 2.5: continue
                    h = sum(x < t < y for t in sw); st = 'out of reach' if h < (y - x) / 1.5 else None
                    dn = x - last(185313, x) < 8 or x - last(1856, x) < 3; tech = last(280719, x) + 18 - x; bl = last(121471, x) + 90 - x
                    st = st or ('in Dance' if dn else 'Technique ready, Blades within 7 s' if tech < 1 and 0 < bl < 7 else 'Technique within 3 s' if tech < 3 else 'other')
                    R[st] += y - x - 1.5; prev = [(round(u - x, 1), N.get(j, j)) for u, j in al if x - 3 <= u <= y + .01]
                    if st in ('in Dance', 'other') and len(ex) < 14: ex.append((round(x), round(y - x, 1), st, prev))
    print(g, {k: round(v / T * 100, 1) for k, v in R.most_common()})
    for e in ex: print('   ', e)
