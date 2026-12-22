"""ground.py: Rotten Ground 1297701, the pool a Rotten Supplies leaves: seconds from the throw that landed on the member to its first tick there, ticks a stay, ticks of several pools on one member within 0.6 s,
and whose pool it is (a pool of a Gatherer whose last throw hit the member itself, or another member)."""
from common import *
for lab, rs in {"logs": [ref(s) for s in REFS], "logs +24": [ref("26582959")], "ours +24": [ours(n) for n in P24], "ours +20": [ours(n) for n in P20]}.items():
    first, stay, own, multi, n, thr, ap, nohit = [], [], collections.Counter(), collections.Counter(), 0, 0, 0, 0
    for r in rs:
        T = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == RS); G = sorted((h[0], h[3], h[1], h[6] + h[7]) for h in r.hits if h[2] == GROUND and h[1] != r.tank); thr += len(T); n += len(G)
        G = [g for g in G if g[3]]; nohit += n - len(G) if len(rs) == 1 else 0
        if r.kind == "ref": ap += sum(c[4] == GROUND for c in r.d["casts"])
        else: ap += 0
        last = {}
        for t, m, g, _ in G:
            if t - last.get((m, g), (-9, 0))[0] < 1.6: last[m, g] = (t, last[m, g][1] + 1)
            else:
                if (m, g) in last: stay.append(last[m, g][1])
                last[m, g] = (t, 1); th = [x for x in T if x[1] == m and x[0] <= t]
                if th: own["own throw" if th[-1][2] == g else "another member's"] += 1; first.append(t - th[-1][0])
        stay += [v[1] for v in last.values()]
        by = collections.defaultdict(list); [by[g].append((t, m)) for t, m, g, _ in G]
        for v in by.values(): multi.update(len({m for u, m in v if t <= u < t + .6}) for t, _ in v)
    print(f"{lab:9s} throws {thr}, applications logged {ap}, ticks {n} = {n / thr:.2f} a throw | first tick s after that Gatherer's throw {q(first, (.1, .25, .5, .75, .9))} | ticks a stay {dict(sorted(collections.Counter(stay).items()))} | {dict(own)} | pools ticking on one member at once {dict(sorted(multi.items()))}")
