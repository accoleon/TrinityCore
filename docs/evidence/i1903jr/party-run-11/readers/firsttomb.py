"""firsttomb.py SET...: at the first two Glacial Tomb volleys of each Avatar fight: yards from the tank to the nearest and second nearest damage dealer, whether the
tank was hit by the first Pulverize, the creatures drawn after the Avatar, and whether the fight ended in a wipe."""
from afights import *
for s in sys.argv[1:]:
    A = collections.Counter()
    for f in fights(s):
        B = {m: g for g, m in f['M'].items()}; o = []
        for v in f['vol'][:2]:
            y = sorted(dist(f['pos'](B[m], v['land']), f['pos'](B['Brew'], v['land'])) for m in ('Feral', 'Arms', 'Outlaw')); y = [x for x in y if x == x]
            if y: o.append(y)
        if not o: continue
        pull = 20 if str(f['spawn']).endswith('65') else 21; P = [t for t, sp, *_ in f['ecasts'] if sp == PULV]
        th = bool(P) and any(r[3] == PULV and r[1] == 'Brew' and P[0] < r[0] < P[0] + 5 for r in f['taken']); far = o[0][0] > 10
        late = [(round(a), b) for a, b in f['drawn'] if 1 < a < 15]
        A[pull, 'far' if far else 'near', 'n'] += 1; A[f['lv'], pull, 'far' if far else 'near'] += 1; A[pull, 'far' if far else 'near', 'tank hit'] += th; A[pull, 'far' if far else 'near', 'wipe'] += bool(f['wipe'])
        if far: print(f"{s} {f['s']} +{f['lv']} pull {pull}: first tombs {f['vol'][0]['land']:.0f} s, dealers {[round(x) for x in o[0]]} yd, drawn after {late}, tank hit {th}, wipe {f['wipe'] and round(f['wipe'])}")
    print(s, dict(sorted((' '.join(map(str, k)), n) for k, n in A.items())))
