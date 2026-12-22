"""Heroic Strikes per roll of Master of Warfare 1269314, rolls counted from the hits on both sides (Unhinged's Mortal Strikes hit in both,
but only the logs write casts for them). REF.pkl OURS.pkl of i1903jl.
A roll = a Mortal Strike 12294, Overpower 7384, Execute 260798 or pressed Slam 1464; hits of one spell within 0.3 s are one use.
Then a pseudo-random distribution (chance = C x rolls since the last upgrade, no roll while the upgrade is up) is replayed over each
warrior's own sequence of rolls and Slam chances; the C whose Heroic Strike count equals the logged one is the fit."""
import pickle, sys, random, collections as C
ref = [x for x in pickle.load(open(sys.argv[1], 'rb')) if x['spec'] == 'Warrior-Arms']
ours = [b for b in pickle.load(open(sys.argv[2], 'rb'))['bots'].values() if b['spec'] == 'Warrior-Arms']
def seq(dmg):
    last, out = {}, []
    for d in sorted(dmg):
        s = d[1]
        if s not in (12294, 7384, 260798, 1464, 1269383): continue
        if d[0] - last.get(s, -9) < .3: continue
        last[s] = d[0]; out.append((d[0], s))
    return out
def lags(rows):
    k = C.Counter()
    for q in rows:
        n = 0; seen = False
        for t, s in q:
            if s == 1269383:
                if seen: k[n] += 1
                n, seen = 0, True
            else: n += 1
    return k
def replay(rows, c, rng, lag):
    """an upgrade is spent at the first moment at least `lag` seconds after it, as the logged one could be"""
    hs = 0
    for q in rows:
        n, up = 0, None
        for t, s in q:
            if up is not None and t - up >= lag: hs += 1; up = None
            if s == 1269383: continue
            if up is None:
                n += 1
                if rng.random() < c * n: up, n = t, 0
    return hs
rng = random.Random(1)
def avg(c):
    p, e, k = 1., 0., 0
    while p > 1e-9 and k < 999: k += 1; q = min(1, c * k); e += k * p * q; p *= 1 - q
    return 1 / e
for name, rows in (('ref24', [seq(x['dmg']) for x in ref if x['label'].startswith('Rq8v')]), ('pool', [seq(x['dmg']) for x in ref if not x['label'].startswith('Rq8v')]), ('party run 9', [seq(b['dmg']) for b in ours])):
    hs = sum(s == 1269383 for q in rows for _, s in q); r = sum(s != 1269383 for q in rows for _, s in q); k = lags(rows); tot = sum(k.values())
    print(name, 'rolls', r, 'Heroic Strikes', hs, 'per roll %.3f' % (hs / r), 'rolls between two, share:', {i: round(k[i] / tot, 2) for i in range(0, 13)})
    for lag in (0.0, 1.5, 3.0):
        best = min((abs(replay(rows, c / 1000, rng, lag) - hs), c / 1000) for c in range(10, 200, 4))
        print('   spent %.1f s after the upgrade: C %.3f, average chance %.3f' % (lag, best[1], avg(best[1])))
print('average chance of C 0.0557: %.3f, of 0.0322: %.3f' % (avg(.0557), avg(.0322)))
