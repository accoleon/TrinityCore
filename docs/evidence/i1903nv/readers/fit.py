"""fit.py: variants of the chance fitted on one set and tried on the other: the events a set's gathers had (health at nothing: deaths and saves; a member's own error ends the gather's time, it is no event)."""
import math, itertools, replay as R
A = {'nb+mj': [f for f in R.load('nb', 'mj') if R.judged(f)], 'no': [f for f in R.load('no') if R.judged(f)]}; R.health(sum(A.values(), []))
base = R.lib('base', '88ea960363c')
def sums(L, F, **over):
    L.constants(1, 1, .5, 1.0); out = []
    for f in F:
        ov = {k: v(f) if callable(v) else v for k, v in over.items()}; o = R.project(L, f, **ov)[1]; e = R.event(f); out.append((min(o[0], 1e3), min(o[1], 1e3), e[1] if e and e[2] else None))
    return out
def one(X, i, who):
    """the constant of one role: events over sum is the maximum of the likelihood of a first event"""
    n = sum(x[2] == who for x in X); s = sum(x[i] for x in X); return n / s if s else 0
def ll(X, i, who, k): return sum(-k * x[i] + (math.log(max(1e-9, 1 - math.exp(-k * max(x[i], 1e-9)))) if x[2] == who else 0) for x in X)
def best(X, i, who):
    k = max(one(X, i, who), 1e-6); 
    for s in (1.5, 1.2, 1.05):
        while True:
            c = max((k / s, k, k * s), key=lambda q: ll(X, i, who, q))
            if c == k: break
            k = c
    return k
if __name__ == '__main__':
    tree = R.lib('tree'); by = lambda f: f['d']['other_reach'] * {20: .50, 24: .62}[f['level']] / .65
    V = {'base': (base, {}), 'reach by level': (base, dict(other_reach=by)), 'reach by damage': (tree, dict(other_reach=by))}
    for n, (L, ov) in V.items():
        X = {k: sums(L, F, **ov) for k, F in A.items()}
        for i, who, name in ((0, 't', 'tank'), (1, 'o', 'others')):
            r = []
            for a, b in (('nb+mj', 'no'), ('no', 'nb+mj')): k = best(X[a], i, who); r.append(f'fit on {a}: {k:.3g} ll {ll(X[a], i, who, k):.1f}; on {b}: ll {ll(X[b], i, who, k):.1f} expected {sum(1 - math.exp(-k * x[i]) for x in X[b]):.1f} seen {sum(x[2] == who for x in X[b])}')
            Y = X['nb+mj'] + X['no']; k = best(Y, i, who); print(f'{n:24} {name:6} | ' + ' | '.join(r) + f' | both {k:.3g} ll {ll(Y, i, who, k):.1f}')
