"""Damage of a press (every hit of the ability until its next press, with what it triggers) and Heroic Strike presses while Master of Warfare 1269391 is held, by creatures struck. per.py DB"""
from out import *
spec = 'Warrior-Arms'; G = ((1, 1), (2, 2), (3, 3), (4, 4), (5, 6), (7, 9), (10, 99))
def f(S):
    n = C.Counter(); a = C.Counter(); c = C.Counter()
    for s in S:
        o = seconds(s, spec); tg = s._tg; k = {x: next(i for i, (p, z) in enumerate(G) if p <= len(tg[x] | tg.get(x - 1, set()) | tg.get(x + 1, set())) <= z) for x in o}; last = {}
        for d in s.dmg:
            if d[1] != spec or d[5] or int(d[0]) not in k or d[0] < 0: continue
            q = SPELLS.name(d[2]); 
            if q in ('Execute', 'Mortal Strike', 'Overpower', 'Heroic Strike', 'Slam', 'Cleave', 'Dreadnaught', 'Reap the Storm'):
                i = k[int(d[0])]; a[i, q] += d[3]
                if d[0] - last.get(q, -9) > .25: c[i, q] += 1
                last[q] = d[0]
    return a, c
A, B = f(logs(spec)), f(ours(sys.argv[1]))
print('thousand damage a press, logs/ours')
for i, g in enumerate(G): print(g, '; '.join(f'{q} {A[0][i, q] / max(A[1][i, q], 1) / 1e3:.0f}/{B[0][i, q] / max(B[1][i, q], 1) / 1e3:.0f}' for q in ('Execute', 'Mortal Strike', 'Overpower', 'Dreadnaught', 'Heroic Strike', 'Slam', 'Cleave', 'Reap the Storm')))
