"""bins.py DB: damage on the boss and on everything else in M by 20 s of the boss's fight: the log, the median of our fights of the route, and the difference on the boss."""
from opening import *
def bins(s, w, e):
    B = [0] * 13; O = [0] * 13
    for x in s.dmg:
        if w[0] <= x[0] < w[1] + 1:
            i = min(int((x[0] - w[0]) // 20), 12); (B if s.ent.get(x[4]) == e else O)[i] += x[3] / 1e6
    return B, O
for route, e in (('blood', 244100), ('log-24460440', 244100), ('blood', 246404)):
    L = load_ref(route); F = fights(L); lb, lo = bins(L, F[e], e); V = []
    for s in load_ours(sys.argv[1], route):
        f = fights(s)
        if e in f: V.append(bins(s, f[e], e))
    f = lambda v: ' '.join(f'{x:5.1f}' for x in v)
    mb = [st.median(v[0][i] for v in V) for i in range(13)]; mo = [st.median(v[1][i] for v in V) for i in range(13)]
    print(BOSS[e], route, len(V), 'fights\n  log boss  ', f(lb), '\n  ours boss ', f(mb), '\n  log other ', f(lo), '\n  ours other', f(mo), '\n  sums boss', round(sum(lb)), round(sum(mb)), 'other', round(sum(lo)), round(sum(mo)))
