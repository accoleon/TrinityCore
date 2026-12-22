"""sets.py: route pulls 1-9 and 10-12 as packs, for the median party at the pull (fresh model: the seeds; and the model a party of run 1 had learned by then): the prefix in route order the
projection lets live, every pack alone, the whole without one pack, and the largest set of any packs that lives, with the seconds it takes."""
import itertools, math, statistics as st, beside as B, state as S, later
from castlib import P
N = {241808: "M", 241809: "Y", 241813: "G", 241814: "T", 241816: "S", 245855: "SPIRIT"}
def table(q, t, nums, m):
    u = later.packs(q, t, nums); lab = lambda x: f"{x[0]}:" + "".join(sorted(N[S.SP[s][0]] for s in x[1])); size = lambda v: sum(len(p) for _, p in v)
    def go(v): r = later.live(q, t, v, m=m); return r[0] is not None and r[1] is None, r
    pre = 0
    while pre < len(u) and go(u[:pre + 1])[0]: pre += 1
    print("   packs", " ".join(lab(x) for x in u)); print(f"   prefix {size(u[:pre])} creatures ({go(u[:pre])[1][0] if pre else 0:.0f} s); all {size(u)}:", "lives" if pre == len(u) else "a member ends at %.0f s" % (go(u)[1][1] or 0))
    print("   without one pack:", "; ".join(f"{lab(x)} {'lives' if ok else 'ends %.0f' % (r[1] or 0)}" for x in u for ok, r in [go([y for y in u if y is not x])]))
    best = []
    for k in range(len(u), 0, -1):
        for v in itertools.combinations(u, k):
            if best and size(v) <= best[0][0]: continue
            ok, r = go(list(v))
            if ok: best.insert(0, (size(v), " ".join(lab(x) for x in v), r[0]))
    if best: print(f"   largest set: {best[0][0]} creatures in {best[0][2]:.0f} s: {best[0][1]}; left {' '.join(lab(x) for x in u if lab(x) not in best[0][1])}")
if __name__ == "__main__":
    for lvl, who in ((20, "tb"), (24, "ub")):
        q = B.PARTIES[who]; med = lambda t0: {k: st.median(B.model(p, t0)[k] for p in B.PARTIES.values() if p.p["level"] == lvl) for k in B.model(q, 10)}
        for name, t, nums, m in (("1-9, fresh", 15, range(1, 10), B.model(q, 10)), ("10-12, fresh", 15, range(10, 13), B.model(q, 10)), ("10-12, median of the models at 300 s", 15, range(10, 13), med(300)), ("1-9, median at 300 s", 15, range(1, 10), med(300))):
            print(f"+{lvl} route pulls {name}: " + ", ".join(f"{k} {v:.3g}" for k, v in m.items())); table(q, t, nums, m)
