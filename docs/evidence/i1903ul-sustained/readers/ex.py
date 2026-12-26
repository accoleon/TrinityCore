"""Bosses, one creature struck, outside the bursts: Execute and Sudden Death above and below 35 percent of the boss's time left; ids and damage of a hit. ex.py DB"""
from out import *
def f(S, spec='Warrior-Arms'):
    n = C.Counter(); ab = C.Counter(); ids = C.Counter(); cr = C.Counter()
    for s in S:
        o = seconds(s, spec); tot = C.Counter(); 
        for d in s.dmg: tot[d[4]] += d[3]
        run = C.Counter(); sec = {}
        for d in s.dmg:
            run[d[4]] += d[3]
            if d[1] == spec and int(d[0]) in o and tot[d[4]] > 5e7:
                sec.setdefault(int(d[0]), 'low' if 1 - run[d[4]] / tot[d[4]] < .35 else 'high')
        for x in sec: n[sec[x], o[x][1]] += 1
        for d in s.dmg:
            x = int(d[0])
            if d[1] == spec and x in sec: ab[(sec[x], o[x][1]), SPELLS.name(d[2])] += 1; ids[SPELLS.name(d[2]), d[2]] += 1; cr[SPELLS.name(d[2])] += d[6]
    return n, ab, ids, cr
A, B = f(logs('Warrior-Arms')), f(ours(sys.argv[1]))
for k in sorted(A[0]):
    if B[0][k]: print(k, 'sec', A[0][k], B[0][k], '|', '; '.join(f'{q} {60 * A[1][k, q] / A[0][k]:.1f}/{60 * B[1][k, q] / B[0][k]:.1f}' for q in ('Execute', 'Mortal Strike', 'Overpower', 'Heroic Strike', 'Slam', 'Cleave', 'Colossus Smash', 'Bladestorm', 'Reap the Storm', 'Melee', "Slayer's Strike", 'Deep Wounds')))
tot = lambda X, q: sum(v for k, v in X[2].items() if k[0] == q)
for q in ('Execute', 'Mortal Strike', 'Overpower', 'Heroic Strike', 'Cleave', 'Melee', "Slayer's Strike", 'Deep Wounds', 'Bladestorm', 'Reap the Storm'): print(q, 'crit', *(f'{X[3][q] / max(tot(X, q), 1):.2f}' for X in (A, B)), {k[1]: (A[2][k], B[2][k]) for k in set(A[2]) | set(B[2]) if k[0] == q})
