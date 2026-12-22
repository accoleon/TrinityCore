"""curves.py: damage k/s a spec by second from the stand and by creatures alive in that second (equal counts), +24 reference / references +21..+25 / ours; then the first damage and
cast on the stack, and the share of living creatures each dealer strikes. Member seconds after its death are left out. Usage: curves.py"""
import statistics as st
from collections import defaultdict
from standlib import *
W = [(-10, -3), (-3, 0), (0, 3), (3, 6), (6, 10), (10, 20), (20, 40)]; B = [(1, 4), (5, 7), (8, 10), (11, 14), (15, 99)]
al = rows(); seen = set(); refs = []
for q in al:
    if q.ref and (q.key, q.S) not in seen: seen.add((q.key, q.S)); refs.append(q)
G = {"+24": [q for q in refs if q.key == R24], "refs": refs, "ours": [q for q in al if not q.ref]}


def dead(q, sp): return 999 if q.ref else q.dead.get(sp, 999)


def table(sp, qs):
    v = defaultdict(lambda: [0.0, 0])
    for q in qs:
        if not q.casts.get(sp) and not q.dmg.get(sp): continue
        d = defaultdict(float)
        for x in q.dmg[sp]: d[int(x[0] // 1)] += x[2]
        for w, (a, b) in enumerate(W):
            for k in range(a, b):
                if k >= min(q.end, dead(q, sp)): break
                n = q.alive(k)
                for i, (lo, hi) in enumerate(B):
                    if lo <= n <= hi: v[w, i][0] += d[k]; v[w, i][1] += 1
    return v


if __name__ == "__main__":
    print("k damage a second (seconds read): columns = s from the stand; rows = creatures alive in the second")
    for sp in SPECS:
        T = {g: table(sp, qs) for g, qs in G.items()}
        print(f"\n{sp:18s}" + "".join(f"{f'{a}..{b}':>30s}" for a, b in W)); print(" " * 18 + "".join(f"{'+24 / refs / ours':>30s}" for _ in W))
        for i, (lo, hi) in enumerate(B):
            print(f"  {lo}-{hi} alive".ljust(18) + "".join(" ".join(f"{T[g][w, i][0] / T[g][w, i][1] / 1e3:4.0f}({T[g][w, i][1]:3d})" if T[g][w, i][1] else "   -     " for g in G).rjust(30) for w in range(len(W))))
    print("\nfirst second with 3+ different creatures struck within 1 s, median (quarter, three quarters); living creatures struck a second at 0-5 / 5-15 s, share")
    for sp in SPECS:
        for g, qs in G.items():
            f, sh = [], [[0, 0], [0, 0]]
            for q in qs:
                r = [(x[0], x[3]) for x in q.dmg.get(sp, ()) if x[0] >= -12]
                if not r: continue
                h = next((t for i, (t, _) in enumerate(r) if len({c for u, c in r[i:i + 80] if u < t + 1}) >= 3), None)
                if h is not None: f.append(h)
                hit = defaultdict(set)
                for t, c in r: hit[int(t // 1)].add(c)
                for j, (a, b) in enumerate(((0, 5), (5, 15))):
                    for k in range(a, b):
                        if k < min(q.end, dead(q, sp)) and q.alive(k) >= 5: sh[j][0] += len(hit[k]); sh[j][1] += q.alive(k)
            if len(f) > 1: a, b, c = st.quantiles(f, n=4); print(f"  {sp:18s}{g:5s} n {len(f):3d}  {b:5.1f} ({a:5.1f}, {c:5.1f})   {sh[0][0] / max(1, sh[0][1]):.2f} / {sh[1][0] / max(1, sh[1][1]):.2f}")
