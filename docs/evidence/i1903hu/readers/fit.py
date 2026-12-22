"""fit.py: the chance of a first death a second, fitted to the recorded gathers up to their first death: c * loss for the members other than the tank (their mean), c * loss^2 for the tank, loss = the projected share of the
pool lost a second, healing not counted. The gather's chance over its projected fight against what happened; held-out: the constants of the other half of the parties."""
import math
from replay import *
import numpy as np
L = NOW(); G = [f for f in F if met(f)]; P = sorted({(f["set"],) + f["key"] for f in G}); half = {p: i % 2 for i, p in enumerate(P)}
def recs(G):
    o = []
    for f in G:
        tr, names, mx = trace(L, f, R=f.get("R")); e = died(f); o.append(dict(f=f, tr=tr, names=names, mx=mx, T=min(e if e is not None else 1e9, f["o"]["fight_s"]), who=f["role"][next(n for s, n in f["deaths"] if s >= 0)] if e is not None else None, half=half[(f["set"],) + f["key"]], lv=f["level"], n=len(met(f))))
    return [g for g in o if g["tr"]]
def series(g, tank, p, fl=.5):
    ii = [i for i, n in enumerate(g["names"]) if (g["f"]["role"][n] == "t") == tank]; return [float(np.mean([(r[i][1] / max(r[i][0], fl * g["mx"][i])) ** p for i in ii])) if ii else 0.0 for r in g["tr"]]
def scale(gs, tank, p):
    ex = d = l = 0
    for g in gs:
        x = series(g, tank, p); T = int(g["T"]) + 1; ex += sum(x[:T]) + x[-1] * max(0, T - len(x))
        if g["who"] and (g["who"] == "t") == tank: d += 1; l += math.log(max(1e-9, x[min(int(g["T"]), len(x) - 1)]))
    return d / ex, d * math.log(d / ex) + l - d
def chance(g, c): return 1 - math.exp(-sum(c[0] * x + c[1] * y for x, y in zip(series(g, False, 1), series(g, True, 2))))
def show(nm, rec, limit=(.2, .25, .3, .35)):
    C = {h: [scale([g for g in rec if h is None or g["half"] == h], t, p) for t, p in ((False, 1), (True, 2))] for h in (None, 0, 1)}; print(f"{nm}: others c {C[None][0][0]:.4f} (halves {C[0][0][0]:.4f} {C[1][0][0]:.4f}) LL {C[None][0][1]:.1f}, tank c {C[None][1][0]:.4f} (halves {C[0][1][0]:.4f} {C[1][1][0]:.4f}) LL {C[None][1][1]:.1f}")
    for lab, w in (("all", lambda g: None), ("held-out", lambda g: 1 - g["half"])):
        V = sorted(((chance(g, [x[0] for x in C[w(g)]]), g) for g in rec), key=lambda v: v[0]); a = [v for v, g in V if g["who"] is None]; b = [v for v, g in V if g["who"]]; print(f"   {lab}: a gather with a death ranks above one without in {np.mean([[x < y for y in b] for x in a]):.3f}")
        print("     chance (mean): deaths/gathers", " ".join(f"{np.mean([x[0] for x in v]):.2f}: {sum(x[1]['who'] is not None for x in v)}/{len(v)}" for v in (V[i * len(V) // 8:(i + 1) * len(V) // 8] for i in range(8))))
        for lv in (20, 24): print(f"     +{lv} let through / of them died:", " ".join(f"at {t}: {sum(v < t and g['lv'] == lv for v, g in V)}/{sum(v < t and g['lv'] == lv and g['who'] is not None for v, g in V)}" for t in limit))
    return [x[0] for x in C[None]]
if __name__ == "__main__":
    show("the logged rows and reach", recs(G))
    for nm, a in (("this build's rows and reach", {}), ("no learning", dict(SHARE=0, PRIOR=1e12, TOP=1e12))): show(nm, recs(as_now(states(**a), G)))
