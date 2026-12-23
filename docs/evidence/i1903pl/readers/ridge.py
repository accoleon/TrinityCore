"""ridge.py: packs 25 to 28 as one gather in the state of each recorded key's model: the projected chance by what is ready, with the head's projection and this tree's, and what it is made of."""
import facts as X, units as U, choose as K, math, statistics as S
R = X.R; F = R.load('no', 'nb', 'mj'); R.health(F); head, tree = X.lib('head', X.HEAD), X.lib('tree')
NS = U.NS; P = {n: NS['packs']('keystone/blood', n) for n in range(15, 34) if ('keystone/blood', n) in NS['PULL']}
def gather(ns): return [(f'{n}.{i}', p) for n in ns for i, p in enumerate(P[n])]
if __name__ == '__main__':
    for lv in (20, 24):
        M = [f for f in F if f['spec'] == 'Blood' and f['level'] == lv and f['src'] == 'no' and not f['o'].get('free')]; last = {f['group']: f for f in M}; M = list(last.values()) or M[-4:]
        for ns in ((25, 26), (25, 26, 27), (25, 26, 27, 28), (28,), (29,), (32, 33), (16, 17, 18, 19, 20, 21, 22), (16, 17, 19, 20, 21, 22)):
            G = gather(ns)
            for ready, lust in ((0, 0), (1, 0), (1, 1)):
                r = []
                for L in (head, tree):
                    v = []
                    for f in M:
                        g = dict(f, d={**f['d'], 'burst_ready': ready, 'lust': lust, 'beside': 0}); x, o = K.chance(L, g, G, []); v.append((x, o[0] / max(1e-9, o[0] + o[1]), o[2]))
                    r.append(tuple(S.median(a[i] for a in v) for i in range(3)))
                print(f"+{lv} packs {ns[0]}-{ns[-1]} ({len(ns)}), {sum(len(p) for k, p in G):2} creatures | majors {'ready' if ready else 'down '} {'haste' if lust else '     '} | head {r[0][0]:.2f} (tank {r[0][1]:.0%}), kill {r[0][2]:.0f} s | tree {r[1][0]:.2f} (tank {r[1][1]:.0%}), kill {r[1][2]:.0f} s")
