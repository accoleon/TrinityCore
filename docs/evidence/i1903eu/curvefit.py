"""curvefit.py: the party's damage per second as D1 n^a (1 + b x), fitted to 3 s windows by summed squares weighted 1/n^a, from the
moment 80% of a fight's most creatures are alive (the draw left out). n = creatures alive; x = the share of the three damage dealers with a
major cooldown running (Incarnation 20 s, Avatar 20 s, Adrenaline Rush 20 s) or, second row, x left out. Lust: a second factor (1 + c l) where the party's haste runs (40 s)."""
import math, sys
from collections import defaultdict
import pack_lib as L
from abil import name
from pulls import fights
CD = {"Druid-Feral": ("Incarnation: Avatar of Ashamane",), "Warrior-Arms": ("Avatar",), "Rogue-Outlaw": ("Adrenaline Rush",)}
LUST = {"Bloodlust", "Heroism", "Time Warp", "Fury of the Aspects"}


def windows(s, w=3):
    al = L.alive_at(s); d = defaultdict(float); out = []
    for rows in s.dmg.values():
        for x in rows:
            d[int(x[0])] += x[2] / 1e6
    on = {sp: [t for t, q in s.casts.get(sp, ()) if name(q, 0) in c] for sp, c in CD.items()}
    lust = [t for c in s.casts.values() for t, q in c if name(q, 0) in LUST]
    for f in fights(s):
        k = f["a"] + f["to_peak"]
        while k + w <= f["b"]:
            n = sum(al.get(k + i, 0) for i in range(w)) / w
            if n >= .9:
                out.append((n, sum(d[k + i] for i in range(w)) / w, sum(any(0 <= k - t < 20 for t in ts) for ts in on.values()) / 3, any(0 <= k - t < 40 for t in lust)))
            k += w
    return out


def fit(ws, usecd=True):
    best = None
    for ai in range(20, 141, 2):
        a = ai / 100
        # rate / n^a = D1 + D1 b x + D1 c l: linear least squares in three terms
        X = [[1.0, x if usecd else 0.0, float(l) if usecd else 0.0] for _, _, x, l in ws]; Y = [r / n ** a for n, r, _, _ in ws]; W = [n ** (2 * a - 1) for n, *_ in ws]
        k = 3 if usecd else 1
        A = [[sum(w * r[i] * r[j] for w, r in zip(W, X)) + (1e-9 if i == j else 0) for j in range(k)] for i in range(k)]; B = [sum(w * r[i] * y for w, r, y in zip(W, X, Y)) for i in range(k)]
        for i in range(k):
            for j in range(i + 1, k):
                f = A[j][i] / A[i][i]; A[j] = [p - f * q for p, q in zip(A[j], A[i])]; B[j] -= f * B[i]
        c = [0.0] * 3
        for i in reversed(range(k)):
            c[i] = (B[i] - sum(A[i][j] * c[j] for j in range(i + 1, k))) / A[i][i]
        e = sum(w * (y - sum(p * q for p, q in zip(c, r))) ** 2 for w, r, y in zip(W, X, Y))
        if best is None or e < best[0]:
            best = (e, a, c)
    e, a, c = best
    return a, c[0], c[1] / c[0], c[2] / c[0]


if __name__ == "__main__":
    pool = {k: [w for s in L.ours(k) for w in windows(s)] for k in L.ARCH}
    pool["ours, all"] = [w for v in list(pool.values()) for w in v]
    for r, k in L.REFS.items():
        pool[f"{r} {k}"] = windows(L.ref(r))
    pool["refs, all"] = [w for r in L.REFS for w in pool[f"{r} {L.REFS[r]}"]]
    print(f"{'':16s} windows |  a    D1 M/s | with cooldowns:  a    D1   cooldown gain  lust gain | mean n, mean x")
    for k, ws in pool.items():
        p, q = fit(ws, False), fit(ws)
        print(f"{k:16s} {len(ws):6d}  | {p[0]:.2f}  {p[1]:.2f}   |                 {q[0]:.2f}  {q[1]:.2f}  {q[2]:+.2f}          {q[3]:+.2f}      | {sum(w[0] for w in ws) / len(ws):.1f} {sum(w[2] for w in ws) / len(ws):.2f}")
    for tag in ("ours, all", "refs, all"):
        print(tag, "rate by creatures alive, cooldown share 0 / 1-2 of 3 / all 3 (windows)")
        for lo, hi in ((1, 1.5), (1.5, 2.5), (2.5, 4.5), (4.5, 6.5), (6.5, 9.5), (9.5, 12.5), (12.5, 30)):
            t = []
            for f in (lambda x: x == 0, lambda x: 0 < x < 1, lambda x: x == 1):
                v = [w[1] for w in pool[tag] if lo <= w[0] < hi and f(w[2])]; t.append(f"{sum(v) / len(v):5.2f} ({len(v):4d})" if v else "    - (   0)")
            print(f"  {lo:4.1f}-{hi:4.1f}  " + "  ".join(t))
