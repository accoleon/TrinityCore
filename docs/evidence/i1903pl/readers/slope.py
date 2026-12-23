"""slope.py: the members beside the tank: what they really lose beyond their healing (replay.measured: the mean square over 5 s, summed over the seconds) over what the projection expects, by how much it expects; and the first deaths in the same groups.
Then the first deaths' likelihood of a chance that grows as the POWER-th power of the projection's sum, fitted on one set and tried on the other."""
import facts as X, math, collections as C
R = X.R; A = {k: [f for f in R.load(*s) if R.judged(f)] for k, s in (('nb+mj', ('nb', 'mj')), ('no', ('no',)))}; R.health(sum(A.values(), [])); L = X.lib('tree'); K = 7.75
def rows(F):
    out = []
    for f in F:
        x, o = X.project(L, f); m = R.measured(f); n = max(1, R.until(f)); out.append((o[1], m[1] * K, n, bool(f['deaths']) and f['deaths'][0][1] in 'dh', f['level'], R.size(f), o[0], bool(f['deaths']) and f['deaths'][0][1] == 't', f['d']['group_ready'], R.event(f)))
    return out
V = {k: rows(F) for k, F in A.items()}
if __name__ == '__main__':
    for k, v in list(V.items()) + [('all', V['nb+mj'] + V['no'])]:
        print('==', k)
        for a, b in ((0, .02), (.02, .05), (.05, .1), (.1, .2), (.2, .35), (.35, .6), (.6, 9)):
            w = [x for x in v if a <= x[0] < b]
            if w: print(f'expected sum {a:.2f} to {b:.2f} | {len(w):3} gathers | loss seen over projected {sum(x[1] for x in w) / sum(x[0] for x in w):.2f} | first deaths {sum(x[3] for x in w)} of {sum(1 - math.exp(-x[0]) for x in w):.1f}')
    for lv in (20, 24):
        for a, b in ((0, .1), (.1, .25), (.25, 9)):
            for n, t in (('ready', lambda x: x[8] >= .5), ('down', lambda x: x[8] < .5)):
                w = [x for v in V.values() for x in v if x[4] == lv and a <= x[0] < b and t(x)]
                if len(w) > 2: print(f'+{lv} expected {a:.2f} to {b:.2f}, group cooldowns {n:5} | {len(w):3} | loss seen over projected {sum(x[1] for x in w) / sum(x[0] for x in w):.2f} | first deaths {sum(x[3] for x in w)} of {sum(1 - math.exp(-x[0]) for x in w):.1f}')
    ll = lambda W, c, p, i=0, e=3: sum((math.log(max(1e-9, 1 - math.exp(-c * x[i] ** p))) if x[e] else -c * x[i] ** p) for x in W)
    grid = [(c / 20, p / 10) for c in range(2, 50) for p in range(3, 15)]
    for a, b in (('nb+mj', 'no'), ('no', 'nb+mj')):
        c, p = max(grid, key=lambda g: ll(V[a], *g)); print(f'fit on {a}: {c:.2f} x sum^{p:.1f} ll {ll(V[a], c, p):.2f} (as is {ll(V[a], 1, 1):.2f}); on {b} {ll(V[b], c, p):.2f} (as is {ll(V[b], 1, 1):.2f})')
    Y = V['nb+mj'] + V['no']; c, p = max(grid, key=lambda g: ll(Y, *g)); c1 = max((q[0] for q in grid), key=lambda q: ll(Y, q, 1)); print(f'both: {c:.2f} x sum^{p:.1f} ll {ll(Y, c, p):.2f}; power 1 with {c1:.2f}: {ll(Y, c1, 1):.2f}; as is {ll(Y, 1, 1):.2f}')
