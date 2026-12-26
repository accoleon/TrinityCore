"""Presses a minute by the number of creatures struck, read from the hits (hits of one ability within 0.25 s are one press): 22980036, 26968381, all logs, ours. presses.py DB SPEC"""
from out import *
KITS = {'Warrior-Arms': ('Execute', 'Mortal Strike', 'Overpower', 'Heroic Strike', 'Slam', 'Cleave', 'Colossus Smash', 'Bladestorm'),
        'Shaman-Elemental': ('Lava Burst', 'Elemental Blast', 'Lightning Bolt', 'Chain Lightning', 'Voltaic Blaze', 'Earthquake', 'Stormkeeper', 'Ascendance', 'Ancestral Swiftness')}
spec = sys.argv[2]; G = ((1, 1), (2, 2), (3, 3), (4, 4), (5, 6), (7, 9), (10, 99)); L = logs(spec)
def f(S):
    n = C.Counter(); c = C.Counter(); w = C.Counter()
    for s in S:
        o = seconds(s, spec); tg = s._tg; k = {x: next(i for i, (a, z) in enumerate(G) if a <= len(tg[x] | tg.get(x - 1, set()) | tg.get(x + 1, set())) <= z) for x in o}
        n.update(k.values()); last = {}
        ev = [(d[0], SPELLS.name(d[2])) for d in s.dmg if d[1] == spec and not d[5]] if spec == 'Warrior-Arms' else [(x[0], SPELLS.name(x[2])) for x in s.casts if x[1] == spec]
        for t, q in ev:
            if q in KITS[spec] and int(t) in k and t >= 0:
                if t - last.get(q, -9) > (1.0 if q == 'Bladestorm' else .25): c[k[int(t)], q] += 1
                last[q] = t
    return n, c
Q = [f([s for s in L if s.name == MAIN[0]]), f([s for s in L if s.name == MAIN[1]]), f(L), f(ours(sys.argv[1]))]
for i, g in enumerate(G):
    print(f'{g} seconds {[q[0][i] for q in Q]}: ' + '; '.join(f'{a} ' + '/'.join(f'{60 * q[1][i, a] / max(q[0][i], 1):.1f}' for q in Q) for a in KITS[spec]) + ' | sum ' + '/'.join(f'{sum(60 * q[1][i, a] / max(q[0][i], 1) for a in KITS[spec]):.1f}' for q in Q))
