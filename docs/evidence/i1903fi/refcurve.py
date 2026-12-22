"""refcurve.py: the +24 reference's damage from its stand to the end of its second gather, 5 s bins with 5 and more creatures alive, fitted by D = D1 n^a (1 + b x)(lust 1.3),
x the share of its three major cooldowns running (cast + 20 s). Weighted by seconds; for reference.py."""
import collections, math, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "i1903eu"))
import pack_lib as L
s = L.ref("26582959"); al = L.alive_at(s); d = collections.Counter(); cd = collections.Counter()
for r in s.dmg.values():
    for x in r: d[int(x[0] // 5)] += x[2] / 5
for sp, r in s.casts.items():
    for t, a in r:
        if a in (107574, 102543, 106951, 13750):
            for i in range(20): cd[int(t) + i, sp] = 1
rows = []
for b in range(7, 42):
    n = sum(al[b * 5 + i] for i in range(5)) / 5
    if n >= 5 and d[b] > 5e5: rows.append((n, sum(v for (t, _), v in cd.items() if b * 5 <= t < b * 5 + 5) / 15, 1.3 if 34 <= b * 5 < 74 else 1, d[b]))
best = min(((sum((math.log(y / l / (D * n ** a * (1 + g * x)))) ** 2 for n, x, l, y in rows), D, a, g) for D in (i * .02e6 for i in range(10, 60)) for a in (i * .05 for i in range(6, 21)) for g in (i * .1 for i in range(0, 21))))
D1, A, GAIN = best[1], best[2], best[3]
if __name__ == "__main__": print(f"{len(rows)} bins: D1 {D1 / 1e6:.2f}M a {A:.2f} b {GAIN:.1f}, rms log error {math.sqrt(best[0] / len(rows)):.2f}"); print(*(f"n {n:.0f} x {x:.2f} lust {l} {y / 1e6:.1f}M/s fit {D1 * n ** A * (1 + GAIN * x) * l / 1e6:.1f}" for n, x, l, y in rows), sep="\n")
