"""Every combination of the packs that stand clear of the party's walks (clear.py) within the 39 spare enemy forces, on 200 draws. usage: python3 combos.py"""
CLEAR = {(1, 0), (2, 0), (4, 0), (9, 0), (10, 0), (11, 0), (12, 0), 12195014, 12195009, 12195027, 12195041, 12195047, 12195050, 12195065, 12195091, 12195057}
import itertools, statistics as st, math, simlib as Z, variants as V, forces as F
X, S = Z.X, Z.S
if __name__ == '__main__':
    Z.strikes(True); ms = V.M; fn = (V.first, V.snow, V.heart); base = [[f(m) for m in ms] for f in fn]; U = []
    for u in sorted(X.IDS): U.append((0, u, [c[0] for c in X.IDS[u]], X.CEN[u]))
    for i, part in ((1, range(16, 22)), (2, range(23, 28))):
        for p in part:
            for ids in S.packs(S.ROUTE[p]): U.append((i, (p, tuple(ids)), [S.SP[k][0] for k in ids], tuple(st.mean(S.SP[k][j] for k in ids) for j in (1, 2))))
    U = [u for u in U if (u[1] if not u[0] else u[1][1][0]) in CLEAR]
    fc = lambda u: sum(F.FC[x] for x in u[2]); memo = {}
    def t(i, out):
        k = (i, frozenset(u[1] for u in out))
        if k in memo: return memo[k]
        if i == 0:
            keep = {u[1]: X.IDS.pop(u[1]) for u in out}; v = [V.first(m) for m in ms]; X.IDS.update(keep)
        else:
            keep = {u[1][0]: S.ROUTE[u[1][0]] for u in out}; gone = {k for u in out for k in u[1][1]}
            for p in keep: S.ROUTE[p] = [k for k in keep[p] if k not in gone]
            v = [fn[i](m) for m in ms]; S.ROUTE.update(keep)
        memo[k] = [a - b for a, b in zip(v, base[i])]; return memo[k]
    best = []
    for i in (0, 1, 2):
        for r in (1, 2, 3, 4):
            for c in itertools.combinations([u for u in U if u[0] == i and 0 < fc(u) <= 39], r):
                f = sum(map(fc, c))
                if f <= 39: d = t(i, c); best.append((st.mean(d), f, i, c, d))
    lab = lambda u: f"{u[1][0]}{'' if u[0] else '.' + str(u[1][1])} ({' '.join(map(str, u[2]))}) at {u[3][0]:.0f},{u[3][1]:.0f}"
    allc = [(b[0], b[1], b[3], b[4]) for b in best] + [(a[0] + b[0], a[1] + b[1], a[3] + b[3], [x + y for x, y in zip(a[4], b[4])]) for a, b in itertools.combinations(best, 2) if a[2] != b[2] and a[1] + b[1] <= 39]
    tot = [sum(x) for x in zip(*base)]; print(f'as routed: median {st.median(tot):.0f}\n| mean s | standard error | median s | draws faster of 200 | forces out | packs left out |\n|' + '---|' * 6)
    for d, f, c, v in sorted(allc, key=lambda x: x[0])[:30]: print(f"| {d:+.0f} | {st.stdev(v) / len(v) ** .5:.0f} | {st.median(v):+.0f} | {sum(x < 0 for x in v)} | {f} | {'; '.join(map(lab, c))} |")
