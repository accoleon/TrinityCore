"""entry_or_load.py: whether the members beside the tank lose less than projected because the fight is heavy or because single creatures' rows stand too high: each second's loss over the rows' (reach taken in), by the creature that is the largest part of the rows' damage and by the load; then the squared error of both corrections, fitted on one set and tried on the other."""
import facts as X, math, collections as C, numpy as np
R = X.R; S = {}; NAMES = {}
for k, src in (('nb+mj', ('nb', 'mj')), ('no', ('no',))):
    F = [f for f in R.load(*src) if R.judged(f)]; R.health(F); S[k] = []
    for f in F:
        d = f['d']; m = R.mult(f['level']) / R.mult(24); L = [l for l in f['life'].values() if l[2] in R.SEED]; O = [v for q, v in f['by'].items() if q[0] != 't']
        q = sum(v[2] or 1e6 for v in O) / len(O); r = d['other_reach'] / 4
        for i in range(4, int(R.until(f))):
            if any(l[2] == R.SQUALL and l[0] <= i < l[1] for l in L): continue
            by = C.Counter()
            for l in L:
                if l[0] <= i - 2 < l[1]: by[l[2]] += R.SEED[l[2]][1] * m * r / q
            if sum(by.values()) > 0: S[k].append((by, sum(sum(v[0][i - 4:i + 1]) for v in O) / 5 / len(O) / q, f['level']))
A = S['nb+mj'] + S['no']; G = C.defaultdict(lambda: [0, 0., 0.])
for by, lost, lv in A:
    e, v = by.most_common(1)[0]; load = sum(by.values()); g = G[e, '0-2 %' if load < .02 else '2-4 %' if load < .04 else '4 % and more']; g[0] += 1; g[1] += lost; g[2] += load
print('largest creature | load | seconds | lost over projected')
for (e, b), g in sorted(G.items()):
    if g[0] >= 60: print(f'{e} | {b:12} | {g[0]:5} | {g[1] / g[2]:.2f}')
E = sorted({e for by, _, _ in A for e in by})
def design(W): return np.array([[by[e] for e in E] for by, _, _ in W]), np.array([l for _, l, _ in W])
fac = lambda x, t, s, fl: np.maximum(fl, t - s * x)
def nn(Xm, y, prior=1.0, w=.0004):   # ridge towards 1, no negative rows
    n = Xm.shape[1]; lam = w * len(y) / 100; b = np.linalg.solve(Xm.T @ Xm + lam * np.eye(n), Xm.T @ y + lam * prior); return np.maximum(b, 0)
for a, b in (('nb+mj', 'no'), ('no', 'nb+mj')):
    Xa, ya = design(S[a]); Xb, yb = design(S[b]); la, lb = Xa.sum(1), Xb.sum(1)
    base = lambda y, p: 1e4 * math.sqrt(((y - p) ** 2).mean())
    one = (la @ ya) / (la @ la); w = nn(Xa, ya); best = min(((t, s) for t in np.arange(.8, 1.8, .05) for s in np.arange(0, 20, .5)), key=lambda z: base(ya, la * fac(la, *z, .6)))
    za = Xa @ w; both = min(((t, s) for t in np.arange(.8, 1.8, .05) for s in np.arange(0, 20, .5)), key=lambda z: base(ya, za * fac(za, *z, .6)))
    print(f'fit on {a}, error on {b} (0.01 % of health a second): rows as they stand {base(yb, lb):.1f} | one factor {one:.2f} {base(yb, lb * one):.1f} | the code\'s load factor {base(yb, lb * fac(lb, 1.25, 8.5, .6)):.1f} | load factor {best[0]:.2f} - {best[1]:.1f} x {base(yb, lb * fac(lb, *best, .6)):.1f} | a factor per creature {base(yb, Xb @ w):.1f} | both {both[0]:.2f} - {both[1]:.1f} x {base(yb, (Xb @ w) * fac(Xb @ w, *both, .6)):.1f}')
Xa, ya = design(A); w = nn(Xa, ya); sh = Xa.sum(0)
print('factor per creature, all sets:', ', '.join(f'{e} {x:.2f}' for e, x, s in sorted(zip(E, w, sh), key=lambda z: -z[2])[:16]))
