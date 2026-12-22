"""freehit.py SET...: every Pulverize hit on a member; whether a Glacial Tomb held it in the cast, its yards from the Avatar each half second of the cast, and
what its movement and casts did (avoid, owner, encounter, rotation rows). -v prints the rows."""
from afights import *
V = '-v' in sys.argv
for s in [a for a in sys.argv[1:] if a != '-v']:
    for f in fights(s):
        B = {m: g for g, m in f['M'].items()}
        for t, sp, xy, d in f['ecasts']:
            if sp != PULV: continue
            for r in f['taken']:
                if r[3] != PULV or not t < r[0] < t + 7: continue
                m = r[1]; tk = [x[0] - t for x in f['taken'] if x[3] == TOMB and x[1] == m and t - 5 < x[0] < t + 5]
                near = min((dist(f['pos'](B[o], t), f['pos'](B['Brew'], t)) for o in ('Feral', 'Arms', 'Outlaw')), default=99)
                print(f"{s} {f['s']} +{f['lv']} {str(f['spawn'])[-2:]} {t:.1f} {m} {100 * (r[4] + r[5]) / r[7]:.0f}% killed {int(r[8])} tomb ticks {[round(x, 1) for x in tk]} yd {[round(dist(f['pos'](B[m], t + k / 2), xy)) for k in range(0, 9)]} land {r[0] - t:.1f} nearest dealer to the tank {near:.0f}")
                if V:
                    for sec, g, fe, ty, e in f['ev']:
                        if g == m and t - 1 < sec < t + 4.3 and (fe in ('avoid', 'owner', 'encounter', 'shelter', 'rotation', 'spacing', 'way', 'step', 'heal', 'move') and ty not in ('done', 'projection', 'cast_unverified', 'learn_cast') or fe == 'controller' and ty == 'order'):
                            print('        ', f'{sec - t:.2f}', fe, ty, json.dumps({k: v for k, v in e.items() if v not in ('', 0, False, None)})[:330])
