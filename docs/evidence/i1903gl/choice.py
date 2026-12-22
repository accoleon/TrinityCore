"""choice.py: conditional logit of the member a Gatherer (Rotten Supplies) or a Striker (Razor Dive) picks among the four non-tanks. A weight of 0 = no effect; exp(weight) = the odds of a member with the property
against one without. own = the caster's previous victim; w.x = hit by another caster of the kind less than x s ago. Standard errors in brackets. Run: uv run --offline --with numpy python choice.py"""
import numpy as np
from common import *
G = {"ref": [ref(s) for s in REFS], "ours": [ours(n) for n in P20 + P24]}
F = ["own", "w0.2", "w3", "w12", "bleeding or ground"]
def rows(rs, sp):
    X = []
    for r in rs:
        non = [g for g in r.role if g != r.tank]; H = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == sp and h[1] != r.tank)
        if sp == BLEED:   # the first tick of each application
            f, seen = [], {}
            for h in H:
                if h[0] - seen.get((h[1], h[2]), -99) > 5: f.append(h)
                seen[h[1], h[2]] = h[0]
            H = f
        prev = {}; hist = []
        for t, m, v in H:
            x = []
            for g in non:
                last = max([a for a, n, w in hist if w == g and n != m], default=-99); d = t - last
                other = {BLEED: RS, RS: BLEED}[sp]; o = any(h[2] == other and h[1] == g and 0 <= t - h[0] < 3 for h in r.hits)
                x.append([prev.get(m) == g, d < .2, .2 <= d < 3, 3 <= d < 12, o])
            X.append((np.array(x, float), non.index(v))); prev[m] = v; hist.append((t, m, v))
    return X
for sp in (RS, BLEED):
    for lab, rs in G.items():
        X = rows(rs, sp); w = np.zeros(len(F))
        for _ in range(60):
            g = np.zeros(len(F)); H = np.eye(len(F)) * 1e-3
            for x, i in X:
                p = np.exp(x @ w); p /= p.sum(); m = p @ x; g += x[i] - m; H += (x - m).T @ ((x - m) * p[:, None])
            w += np.linalg.solve(H, g)
        se = np.sqrt(np.diag(np.linalg.inv(H))); print(NAME[sp], lab, len(X), "casts: ", "  ".join(f"{f} {np.exp(a):.2f}x ({a:+.2f}, {s:.2f})" for f, a, s in zip(F, w, se)))
