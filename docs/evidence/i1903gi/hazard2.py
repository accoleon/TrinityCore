"""hazard2.py: the windows of margin.py (everybody alive, 12 creatures and more, or 6 to 11) by the mean health the creatures have left and by the lowest member's health: died within 30 s / asked."""
import collections, beside as B, state as S, margin as M
from castlib import P
for name, parties, lv in (("run 1", B.PARTIES, 20), ("run 1", B.PARTIES, 24), ("i1903dd run 5", S.parties("/tmp/gi/dd5.pkl"), 24)):
    A = collections.defaultdict(lambda: [0, 0]); L = collections.defaultdict(lambda: [0, 0]); X = collections.defaultdict(lambda: [0, 0])
    for n, q, t, F, d in M.seconds(parties, lv):
        k = 1.1 ** (lv - 24); hp = [min(1, q.health(u, t, C) / C) for u in F for C in [P.HP.get(q.cr[u]["entry"], 2.5e7) * k]]; g = "12+" if len(F) > 11 else "6-11"
        h = sum(hp) / len(hp); h = "over 75%" if h > .75 else "50-75%" if h > .5 else "25-50%" if h > .25 else "under 25%"
        low = min(q.member(m, t) for m in q.p["members"]); low = "low 80+" if low > .8 else "60-80" if low > .6 else "under 60"
        r = B.project(q, t, F, []); f = r[0] is not None and r[1] is None
        for T, k in ((A, (g, h)), (L, (g, low)), (X, (g, f, h in ("25-50%", "under 25%")))): T[k][0] += 1; T[k][1] += d
    f = lambda T: "; ".join(f"{' '.join(map(str, k))} {v[1]}/{v[0]}" for k, v in sorted(T.items(), key=str))
    print(f"{name} +{lv}\n  health left: {f(A)}\n  lowest member: {f(L)}\n  projection lives, health under half: {f(X)}")
