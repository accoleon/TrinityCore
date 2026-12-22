"""curve.py: damage a second at 5, 8, 11 and 17 creatures, 0-10 s and 10-40 s of a stand. log(damage) = a + b log(alive) over the windows of gap.py, one curve a side; median curve (least absolute
deviations) and the quarters of the residuals; the range in brackets is the 10-90% spread over resampled fights. References are scaled to our attack power (AP_FERAL, AP_OUTLAW)."""
import math, random
from gap import *
def lad(P):
    """least absolute deviations of y = a + b x by reweighting"""
    w = [1.0] * len(P); a = b = 0
    for _ in range(40):
        S = sum(w); mx = sum(q * x for q, (x, y) in zip(w, P)) / S; my = sum(q * y for q, (x, y) in zip(w, P)) / S
        sxx = sum(q * (x - mx) ** 2 for q, (x, y) in zip(w, P)); b = sum(q * (x - mx) * (y - my) for q, (x, y) in zip(w, P)) / sxx if sxx else 0; a = my - b * mx
        w = [1 / max(.02, abs(y - a - b * x)) for x, y in P]
    return a, b
def fit(W): return lad([(math.log(max(1, n)), math.log(max(1, d))) for n, d, s, l in W])
def at(ab, n): return math.exp(ab[0] + ab[1] * math.log(n)) / 1e3
def spread(W, n, k=60):
    G = defaultdict(list)
    for w in W: G[w[2].q.label, id(w[2].q)].append(w)
    ks = list(G); rnd = random.Random(1); v = [at(fit([w for _ in ks for w in G[rnd.choice(ks)]]), n) for _ in range(k)]
    return med(v, .1), med(v, .9)
def ref_windows(spec, lo, hi, a0, sel=lambda q: True): return [(n, d * a0 / s.q.ap, s, l) for r in ref_runs(spec) if sel(r) for n, d, s, l in windows(stands(r), lo, hi) if n >= 3.5]
if __name__ == "__main__":
    for spec in FULL:
        a0 = AP[spec] or med([r.ap for r in ref_runs(spec)]); O_ = [s for r in our_runs(spec) for s in stands(r)]
        print(f"\n{spec} (references at attack power {a0:.0f}), k damage a second: reference lower quarter / median curve [spread] / upper quarter | ours, median curve [spread] | ours / reference")
        for lo, hi in ((0, 10), (10, 40)):
            W = ref_windows(spec, lo, hi, a0); O = [w for w in windows(O_, lo, hi) if w[0] >= 3.5]; f, g = fit(W), fit(O); res = [math.log(d) - f[0] - f[1] * math.log(n) for n, d, s, l in W]
            print(f"  {lo}-{hi} s: reference exponent {f[1]:.2f} over {len(W)} windows of {len({id(w[2].q) for w in W})} fights; ours {g[1]:.2f} over {len(O)}")
            for n in (5, 8, 11, 17):
                m, o, (a, b), (c, e) = at(f, n), at(g, n), spread(W, n), spread(O, n); top = max(w[0] for w in O)
                print(f"    {n:2d} creatures: {m * math.exp(med(res, .25)):5.0f} / {m:5.0f} [{a:.0f}-{b:.0f}] / {m * math.exp(med(res, .75)):5.0f} | {o:5.0f} [{c:.0f}-{e:.0f}]{' (beyond our largest, ' + format(top, '.0f') + ')' if n > top else ''} | {o / m:.2f}")
