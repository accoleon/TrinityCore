"""grid.py: every candidate of the drop rule against every criterion: DROP_RISE r, UNHEALED_SEC u. Per half judged with the other half's drops: first deaths missed / false alarms; with the drops of all; party run 1's +24
pull decisions (creatures chosen, expected gathers with a death per 100 creatures from hazard.py's rates); does the +24 reference's first gather live, with that log's own measured drops (refdrops.py).
The rule before is the first line. The values in the code were chosen from this table, so neither half is an untouched judge of them."""
from concurrent.futures import ProcessPoolExecutor
import seeds, plan as Q
from plan import *
U0 = __import__("re").search(r"UNHEALED_SEC = [0-9.]+", Path(H).read_text())[0]
REFD = {241808: 0.0, 241809: 0.0, 245855: 567e3, 241813: 396e3, 241814: 0.0, 241816: 566e3}
def ref(L, P):
    a = [(241809, 5), (241809, 5), (241809, 6), (241809, 6), (SP, 7), (241814, 7), (241808, 5), (241808, 6), (241816, 6), (241816, 6), (241816, 8), (241816, 48)] + [(241813, x) for x in (0, 0, 0, 3, 6, 0)]
    c = dict(tg=[(HP[e], e, float(t)) for e, t in a], body=[(True, 1.465e6, 1.465e6, .38, 1.09)] + [(False, x, x, .9 / 4, .66) for x in (1.05e6, 1.10e6, 1.146e6, 1.0e6)],
        rows={e: (G.SEED[e][0], 0.0 if e == TENDER else G.SEED[e][1]) for e in HP}, k=1.0, draw=12.0, d1=1.32e6, a=.65, lust=True, burst=1.0, heal=365e3)
    r = run(L, c, dict(P, drop={**P["drop"], **REFD}) if "drop" in P and P["drop"] else P); return "lives" if r[1] is None else "ends at %.0f s" % r[1]
def go(x):
    r, u = x; F = ALL(); old = r is None; LL = BEFORE() if old else lib(f"g{r}_{u}", H, [(U0, f"UNHEALED_SEC = {u}")]); out = []
    dr = lambda h: {e: asym(seeds.table(F, h)[0][e if e != 245752 else 241816], r) for e in NEW["drop"]}
    for h in (0, 1, None):
        P = OLD if old else dict(NEW, drop=dr(None if h is None else 1 - h)); s = score([c for c in CASES if h is None or c[0]["half"] == h], [run(LL, c, P) for f, c in CASES if h is None or f["half"] == h])["all"]; out.append("%d/%d" % (s[1], s[2]))
    R = G.Rec(X.DB, 50, "/tmp/gp/pr1.pkl"); O = [o for o in X.replay(R, LL, X.Rows(G.SPIKE, G.FROM, *(() if old else (P["drop"],))), X.heals(X.DB, 50), not old) if R.lv[o["p"]] == 24]; n = pr = 0
    for o in O:
        d = o["d"]; tg = [(HP.get(e, 25e6), e, i * 3.0) for i, e in enumerate(o["tg"])]; pr += expect(tg, G.bodies(R, d, o["p"]), max(9, 3.0 * len(tg)), d["d1"], d["aoe_exp"], d["lust"], d["burst_ready"])[1]; n += len(tg)
    return f"{'before' if old else f'r {r} u {u}':12s} half 0 {out[0]:7s} half 1 {out[1]:7s} all {out[2]:7s} | +24 creatures {n} deaths/100 {100 * pr / n:.2f} | reference {ref(LL, P)}"
if __name__ == "__main__":
    print("missed/false alarms")
    with ProcessPoolExecutor(8) as ex:
        for l in ex.map(go, [(None, 0)] + [(r, u) for r in (3, 4, 5) for u in (0.0, 1.0, 1.5, 2.0, 3.0, 3.25, 3.5, 3.75, 4.0)]): print(l, flush=True)
