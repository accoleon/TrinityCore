"""big.py S.pkl: seconds of trash combat with eight or more alive, by specialization: k/s, distinct creatures struck in 3 s against the alive ones, seconds away (dead; no cast and no blow for 2.5 s or longer),
k/s by seconds since the eighth creature was engaged, and how the pack stands: share of the pack within 10 yd of nothing is not in the logs, so struck/alive stands for it."""
import sys, bisect, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); PH = [(0, 5), (5, 10), (10, 20), (20, 30), (30, 45), (45, 200)]
def waves(x):
    T = [i for i in x.trash if len(x.alive[i]) >= 8]; return lib.spans(T, 6)
R = {}
for k, ss in G.items():
    r = C.defaultdict(C.Counter); W = []
    for x in ss:
        act = {}
        for sp in lib.SPECS:
            a = sorted([t for t, _ in x.s["c"][sp]] + [d[0] for d in x.s["d"] if d[1] == sp and not d[8]]); ct = sorted(t for t, _ in x.s["c"][sp]); act[sp] = (a, ct)
        for a, b in waves(x):
            W.append(b - a + 1)
            for i in range(int(a), int(b) + 1):
                al = x.alive[i]; ph = next(j for j, (p, q) in enumerate(PH) if p <= i - a < q) if i - a < 200 else len(PH) - 1
                r["all"]["s"] += 1; r["all"]["alive"] += len(al); r["ph", ph]["s"] += 1; r["ph", ph]["alive"] += len(al)
                for sp in lib.SPECS:
                    q = r[sp]; q["d"] += x.dmg[sp][i]; r["ph", ph][sp] += x.dmg[sp][i]
                    if any(s == sp and u <= i < v for s, u, v in x.s["dead"]): q["dead"] += 1; continue
                    ct = act[sp][1]; j = bisect.bisect_right(ct, i + .5); gap = (ct[j] if j < len(ct) else 1e9) - (ct[j - 1] if j else -1e9)
                    if gap > 2.5: q["nocast"] += 1; r["ph", ph]["nocast", sp] += 1
                    h = set().union(*(x.hit[sp].get(z, ()) for z in (i - 1, i, i + 1))) & al; q["struck"] += len(h); r["ph", ph]["struck", sp] += len(h)
                    q["cast"] += bisect.bisect_left(ct, i + 1) - bisect.bisect_left(ct, i)
    R[k] = (r, W, len(ss))
print("side | waves a key, median length | alive | spec: k/s, struck of alive in 3 s, no cast for over 2.5 s %, dead %, casts a minute")
for k, (r, W, m) in R.items():
    n = r["all"]["s"]; print(k, "|", round(len(W) / m, 1), st.median(W), round(n / m), "s |", round(r["all"]["alive"] / n, 1), "|", " | ".join(f"{sp} {q['d'] / n / 1e3:.0f}, {q['struck'] / r['all']['alive']:.2f}, {100 * q['nocast'] / n:.0f}, {100 * q['dead'] / n:.0f}, {60 * q['cast'] / n:.0f}" for sp in lib.SPECS for q in [r[sp]]))
print("\nby seconds since eight were alive: seconds a key, alive, k/s (struck share, no cast %)")
for j, (a, b) in enumerate(PH):
    for k, (r, W, m) in R.items():
        q = r["ph", j]; n = q["s"]
        if n: print(f"{a}-{b}", k, "|", round(n / m), round(q["alive"] / n, 1), "|", " | ".join(f"{sp} {q[sp] / n / 1e3:.0f} ({q['struck', sp] / q['alive']:.2f}, {100 * q['nocast', sp] / n:.0f})" for sp in lib.SPECS))
