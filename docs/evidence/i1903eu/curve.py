"""curve.py: party damage a second against the creatures alive and against the creatures hit in the second; exponents; ours pooled per run.
Usage: curve.py [ref|run ...]"""
import math, sys
from collections import defaultdict
import pack_lib as L
from pack_lib import mpc
BANDS = ((1, 1), (2, 2), (3, 3), (4, 5), (6, 7), (8, 10), (11, 14), (15, 30))


def seconds(s):
    n = L.alive_at(s); d = defaultdict(float); hit = defaultdict(set)
    for spec, rows in s.dmg.items():
        for t, sp, amt, tgt, *_ in rows:
            d[int(t)] += amt; hit[int(t)].add(tgt)
    return [(n[k], len(hit.get(k, ())), d.get(k, 0.0)) for k in n]


def fit(rows, i=0):
    """least squares of log(mean damage) on log(n), weighted by seconds, over exact counts"""
    b = defaultdict(lambda: [0, 0.0])
    for r in rows:
        if r[i]:
            b[r[i]][0] += 1; b[r[i]][1] += r[2]
    pts = [(math.log(n), math.log(v[1] / v[0]), v[0]) for n, v in b.items() if v[0] >= 5 and v[1] > 0]
    sw = sum(p[2] for p in pts); mx = sum(p[0] * p[2] for p in pts) / sw; my = sum(p[1] * p[2] for p in pts) / sw
    a = sum(p[2] * (p[0] - mx) * (p[1] - my) for p in pts) / sum(p[2] * (p[0] - mx) ** 2 for p in pts)
    return a, math.exp(my - a * mx)


def show(label, rows, k=1):
    cells = []
    for lo, hi in BANDS:
        x = [r for r in rows if lo <= r[0] <= hi]
        cells.append(f"{sum(r[2] for r in x) / len(x) / 1e6:5.2f}/{sum(r[1] for r in x) / len(x):4.1f}/{len(x) / k:4.0f}" if len(x) >= 5 else " " * 15)
    a, m = fit(rows); ah, mh = fit(rows, 1)
    print(f"{label:22s} " + " ".join(cells) + f"  alive: {m / 1e6:.2f}M n^{a:.2f}  hit: {mh / 1e6:.2f}M n^{ah:.2f}  mean n {sum(r[0] for r in rows) / len(rows):.1f}")


if __name__ == "__main__":
    print("M damage a second / creatures hit in the second / seconds (per party), by creatures alive\n" + " " * 23 + " ".join(f"{f'{a}-{b}':>15s}" for a, b in BANDS))
    for sel in L.REFS:
        s = L.ref(sel); show(s.label, seconds(s))
    pool = []
    for k in L.ARCH:
        ps = L.ours(k); rows = [r for s in ps for r in seconds(s)]; pool += rows
        show(f"ours {k} ({len(ps)})", rows, len(ps))
    show("ours pooled", pool)
