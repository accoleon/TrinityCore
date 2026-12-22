"""extremes.py: what the largest 2 s windows of one member (3000k at +24 and more) are made of: party, second, member, hits by spell, the different creatures behind them, health lost and absorbed."""
from windows import *
for r in [ref(s) for s in REFS] + [ours(n) for n in P20 + P24]:
    H = collections.defaultdict(list)
    for h in r.hits:
        if h[2] in U and h[1] != r.tank: H[h[1]].append(h)
    for g, v in H.items():
        last = -9
        for i, h in enumerate(v):
            w = [x for x in v[i:] if x[0] < h[0] + 2]; s = sum(U[x[2]] for x in w)
            if s >= 3000 and h[0] > last + 4:
                last = h[0]; c = collections.Counter(NAME[x[2]] for x in w); m = {k: len({x[3] for x in w if NAME[x[2]] == k}) for k in c}
                print(f"{r.n:4s} {h[0]:6.1f} {r.role[g].split('-')[-1]:11s} {s:6d}k  " + ", ".join(f"{k} x{n} from {m[k]}" for k, n in c.items()), f"| raw {sum(x[5] for x in w) // 1000}k lost {sum(x[6] for x in w) // 1000}k absorbed {sum(x[7] for x in w) // 1000}k")
