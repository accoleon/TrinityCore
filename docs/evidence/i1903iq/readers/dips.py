"""dips.py ALL.pkl: in the recorded pulls, every time a member but the tank falls to a quarter of its health or less while a bellow still burns it (4 s apart at least): how often it is dead within 4 s, by how low it fell, with and without
a raid cooldown cast in the 6 s before or the 4 s after, and when a second member stood that low too."""
import pickle, sys, collections as C
R = C.defaultdict(lambda: [0, 0])
for p in pickle.load(open(sys.argv[1], 'rb')):
    for s in p['M']:
        last = -9
        for t, h in p['hp'][s]:
            b = max((v for v in p['bel'] if v <= t), default=None)
            if s == 'Tank' or not 0 < h <= .25 or t < last + 4 or b is None or not .3 < t - b < 9.5: continue
            last = t; at = lambda m: next((v for q, v in reversed(p['hp'][m]) if q <= t), 1)
            two = any(m != s and 0 < at(m) <= .25 for m in p['M']); raid = any(t - 6 < x < t + 4 for x, *_ in p['raid']); died = any(m == s and t - .05 < x < t + 4 for x, m in p['died'])
            k = (raid, next(x for x in (5, 10, 15, 20, 25) if h * 100 <= x), two); R[k][0] += 1; R[k][1] += died
for raid in (False, True):
    print('with a raid cooldown near' if raid else 'without one')
    for x in (5, 10, 15, 20, 25): print(f'  health {x - 5}-{x} %: ' + ', '.join(f"{'a second member as low' if two else 'alone'} {R[raid, x, two][1]} dead of {R[raid, x, two][0]}" for two in (False, True)))
