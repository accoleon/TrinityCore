"""limit7.py DB RUN ROUNDS.pkl: per party what stood at the time limit and the events before it."""
import sys, pickle
from common import *
P7 = pickle.load(open(sys.argv[3], 'rb'))
for P in parties():
    s = P['s']; E = [(t, g, k, J(p)) for t, g, k, p, x, y in P['ev']]; X = P7[s]
    forces = max([d['forces'] for t, g, k, d in E if k == 'run.keystone_forces' and t <= 1921 and 'forces' in d] or [0])
    deaths = [(t, P['M'][g], d.get('killer_name')) for t, g, k, d in E if k == 'death.died' and t <= 1921]
    bosses = [n for n, a, z, r, i in P['enc'] if r == 'kill' and z <= 1921]
    print(f"== {s} +{P['lv']}: at 1921 s bosses {len(bosses)}, forces {forces}, deaths {len(deaths)}, wipes {[round(w) for w in P['wipes'] if w <= 1921]}; route pull 12 dead {X['p12'] and round(X['p12'])}")
    if deaths: print(f"   first death {deaths[0][0]:.0f} s {deaths[0][1]} < {deaths[0][2]}")
    for g in X['G']:
        if g['wipes'] and g['t'] <= 1921: print(f"   wiped in the gather at {g['t']:.0f}: chosen {g['chosen']}+{g['beside']}, met {g['met']}, extra {g['extra']}, deaths {g['deaths']}, first {g['first']}, route pulls {g['pulls']}")
    for w in [w for w in P['wipes'] if w <= 1921]:
        v = [(t, m, k) for t, m, k in deaths if w - 40 <= t <= w + 2]
        print(f"   wipe {w:.0f}: " + ', '.join(f"{t:.0f} {m} < {k}" for t, m, k in v))
    for n, a, z, r, i in P['enc']:
        if a <= 1921: print(f"   {n} {a:.0f}-{z:.0f} {r}")
