"""Which pack the key could leave out: the guide's route holds 768 enemy forces of 729. One pack at a time is taken out of route pulls 1-12, 16-21 and 23-27.
usage: python3 drop.py [samples]"""
import sys, statistics as st, simlib as Z, variants as V, forces as F
X, S = Z.X, Z.S; SPARE = 39
if __name__ == '__main__':
    Z.strikes(True); n = int(sys.argv[1]) if len(sys.argv) > 1 else 100; ms = V.M[:n]
    base = [[f(m) for m in ms] for f in (V.first, V.snow, V.heart)]; rows = []
    for u in sorted(X.IDS):
        e = [c[0] for c in X.IDS[u]]; f = sum(F.FC[x] for x in e)
        if f > SPARE: continue
        keep = X.IDS.pop(u); v = [V.first(m) for m in ms]; X.IDS[u] = keep; rows.append((st.mean(v) - st.mean(base[0]), f'{u[0]}.{u[1]}', e, f))
    for part, fn in ((range(16, 22), V.snow), (range(23, 28), V.heart)):
        for p in part:
            for ids in S.packs(S.ROUTE[p]):
                e = [S.SP[i][0] for i in ids]; f = sum(F.FC[x] for x in e)
                if f > SPARE: continue
                keep = S.ROUTE[p]; S.ROUTE[p] = [i for i in keep if i not in ids]; v = [fn(m) for m in ms]; S.ROUTE[p] = keep; rows.append((st.mean(v) - st.mean(base[1 if p < 22 else 2]), str(p), e, f))
    print('| pack of route pull | creatures | forces | health M | seconds, mean |\n|---|---|---|---|---|')
    for d, p, e, f in sorted(rows, key=lambda r: r[0]): print(f"| {p} | {' '.join(map(str, e))} | {f} | {sum(F.hp(x) for x in e) / 1e6:.0f} | {d:+.0f} |")
