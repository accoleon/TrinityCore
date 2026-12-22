"""Which rule names the creature the references' damage dealers aim at. Tuned on every second gather, judged on the others.
fit_priority.py refs.pkl incoming-seeds.txt"""
import pickle, sys, itertools, collections as C
import numpy as np
from prio_ref import ST, hp_at, alive, hp_boss, windows
R = pickle.load(open(sys.argv[1], 'rb'))
IN = {}
for l in open(sys.argv[2]).read().split('\n')[1:]:
    f = l.split('\t')
    if len(f) > 4: IN[int(f[0])] = (float(f[3]), float(f[4]))
TANK = {'Brewmaster', 'Guardian', 'Blood', 'Restoration', 'Holy'}
ev = []      # (half, spec, creatures: tank dps, other dps, health share, neighbours, entry, summoner; chosen index, last index)
for x, r in R.items():
    scale = 1.1 ** (r['level'] - 24)
    for n, (a, b, m) in enumerate(windows(r)):
        last = {}
        for t, p, _, nm, k, cx, cy in r['casts']:
            s = r['players'][p]['spec'].split('-')[-1]
            if s in TANK or not a <= t <= b or k is None or nm not in ST.get(s, ()): continue
            liv = {q: hp_at(c, t) for q, c in r['creatures'].items() if alive(c, t)}
            if k not in liv or any(hp_boss(r['creatures'][q]) for q in liv): continue
            near = [q for q, h in liv.items() if ((h[2] - cx) ** 2 + (h[3] - cy) ** 2) ** .5 <= 9 or q == k]
            if len(near) < 3: continue
            H = np.array([liv[q][1] for q in near], float); X = np.array([liv[q][2:4] for q in near])
            D = np.hypot(*(X[:, None] - X[None]).transpose(2, 0, 1)) <= 8
            I = np.array([IN.get(r['creatures'][q]['entry'], (80000, 5000)) for q in near]) * scale
            ev.append((n % 2, s, I, H / max(H.max(), 1), D, near.index(k), near.index(last[p]) if last.get(p) in near else -1,
                       [r['creatures'][q]['entry'] for q in near], np.array([r['creatures'][q]['max'] for q in near], float)))
            last[p] = k
CASTER = {241814, 245145, 245190, 241872}   # creatures whose interruptible casts the references kick
def score(e, W, p, K, tau, cw, keep):
    c = np.array([q in CASTER for q in e[7]], float)
    s = e[2][:, 1] + tau * e[2][:, 0] + cw * c + W * e[3] ** p
    v = K * s + e[4] @ s
    if e[6] >= 0: v[e[6]] *= keep
    return v
fresh = lambda e: e[6] < 0
def judge(half, P, keep=1.0, only=None):
    g = [np.argmax(score(e, *P, keep)) == e[5] for e in ev if e[0] == half and (only is None or only(e))]
    return np.mean(g), len(g)
print('casts', len(ev), '; choices with the last target gone or none:', sum(fresh(e) for e in ev if e[0] == 0), 'tuning,', sum(fresh(e) for e in ev if e[0] == 1), 'judging')
base = {'most health now': lambda e: np.argmax(e[3]), 'most maximum health': lambda e: np.argmax(e[8] + e[3]), 'most damage a second': lambda e: np.argmax(e[2][:, 1] + .1 * e[2][:, 0]),
        'least health': lambda e: np.argmin(e[3]), 'any (chance)': None}
for n, f in base.items():
    print('  %-24s fresh choices' % n, ['%.3f' % np.mean([f(e) == e[5] if f else 1 / len(e[3]) for e in ev if e[0] == h and fresh(e)]) for h in (0, 1)],
          'all casts', ['%.3f' % np.mean([f(e) == e[5] if f else 1 / len(e[3]) for e in ev if e[0] == h]) for h in (0, 1)])
best = []
for P in itertools.product((0, 30e3, 100e3, 200e3, 400e3), (1, 2, 4), (2, 5, 20), (0, .1, .3), (0, 50e3, 100e3, 200e3)):
    best.append((judge(0, P, 1.0, fresh)[0], judge(0, P)[0], P))
best.sort(key=lambda b: -b[0] - b[1])
print('W (a second of the fight), p, F/A, tank share, caster: fresh / all on the tuning half, fresh / all on the judging half')
for b in best[:8]: print('  ', b[2], '%.3f / %.3f' % b[:2], '%.3f / %.3f' % (judge(1, b[2], 1.0, fresh)[0], judge(1, b[2])[0]))
P = best[0][2]
print('  the last target kept unless another is worth 1, 1.25, 1.5, 2 times it:', ['%.3f / %.3f' % (judge(0, P, k)[0], judge(1, P, k)[0]) for k in (1, 1.25, 1.5, 2)])
sp = lambda e: 245855 in e[7]
print('  with a Spirit of Hunger beside: %.3f of %d / %.3f of %d' % (*judge(0, P, 1.5, sp), *judge(1, P, 1.5, sp)))
print('  casts at another creature than the last one: %.3f' % np.mean([e[6] != e[5] for e in ev if e[6] >= 0]))
mis = C.Counter()
for e in ev:
    i = np.argmax(score(e, *P, 1.0))
    if i != e[5] and fresh(e): mis[e[7][i], e[7][e[5]]] += 1
print('  misses of fresh choices (rule, reference):', mis.most_common(14))
