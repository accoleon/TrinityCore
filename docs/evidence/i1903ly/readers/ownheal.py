"""ownheal.py: what the tank's own healing follows, over windows of 20 s of the recorded gathers (tank alive): least squares through 0 on one or two of its raw damage, its loss, the party's damage and its health."""
from tank_stats import F
def rows(spec, log, step=20):
    out = []
    for f in F:
        if f['spec'] != spec or (f['src'] == 'ref') != log or f['boss']: continue
        n = int(min([d[0] for d in f['deaths'] if d[1] == 't'] + [len(f['t_raw'])])); m = (1.75e6 if spec == 'Blood' else 1.6e6) if log else f['maxhp'].get('t', 1.45e6)
        for a in range(0, n - step + 1, step):
            s = lambda k: sum(f[k][a:a + step]) / step
            if s('t_raw') > 3e4: out.append((s('t_own_heal'), s('t_raw'), s('t_lost'), s('dmg'), m, s('t_own_abs'), s('t_own_eff'), s('t_ext_heal')))
    return out
def lsq(X, y):
    """least squares through 0 by the normal equations"""
    k = len(X[0]); A = [[sum(r[i] * r[j] for r in X) for j in range(k)] + [sum(r[i] * v for r, v in zip(X, y))] for i in range(k)]
    for i in range(k):
        p = A[i][i]; A[i] = [v / p for v in A[i]]
        for j in range(k):
            if j != i: A[j] = [u - A[j][i] * v for u, v in zip(A[j], A[i])]
    return [r[k] for r in A]
if __name__ == '__main__':
    for spec in ('Blood', 'Brewmaster'):
        for log in (False, True):
            r = rows(spec, log); y = [x[0] for x in r]; mean = lambda i: sum(x[i] for x in r) / len(r); tot = sum((v - mean(0)) ** 2 for v in y)
            print(spec, 'log' if log else 'ours', len(r), *(f'{n} {mean(i) / 1e3:.0f}k' for n, i in (('own', 0), ('raw', 1), ('lost', 2), ('dmg', 3), ('own abs', 5), ('others heal', 7))))
            for name, cols in (('raw', [1]), ('lost', [2]), ('dmg', [3]), ('health', [4]), ('raw+health', [1, 4]), ('lost+health', [2, 4]), ('raw+dmg', [1, 3]), ('dmg+health', [3, 4])):
                X = [[x[c] for c in cols] for x in r]; c = lsq(X, y); print('   ', name, [round(v, 3) for v in c], 'R2 %.2f' % (1 - sum((v - sum(p * q for p, q in zip(c, x))) ** 2 for v, x in zip(y, X)) / tot))
            print('    own absorbs on raw, own heal', [round(v, 2) for v in lsq([[x[1], x[0]] for x in r], [x[5] for x in r])], 'p90 of own absorbs a second over health %.3f' % sorted(x[5] / x[4] for x in r)[int(.9 * len(r))])
            for lo, hi in ((0, 1.5e5), (1.5e5, 3e5), (3e5, 5e5), (5e5, 8e5), (8e5, 9e9)):
                w = [x for x in r if lo <= x[1] < hi]
                if len(w) > 3: m = lambda i: sum(x[i] for x in w) / len(w); print(f'    raw {m(1)/1e3:.0f}k n {len(w)}: reach {m(2)/m(1):.2f} own absorbs {m(5)/m(1):.2f} own heal over health {m(0)/m(4):.3f} over loss {m(0)/m(2):.2f} dmg {m(3)/1e6:.2f}M')
