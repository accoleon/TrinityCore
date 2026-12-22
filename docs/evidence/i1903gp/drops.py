"""drops.py: per entry and key level the worst drop one creature made in one fight (0 when it landed nothing), before the first death; mean and quantiles; and by creatures alive at the window."""
from common import *
F = ALL()
for lv in (24, 20):
    D = collections.defaultdict(list); S = collections.defaultdict(list); B = collections.defaultdict(list); X = collections.defaultdict(list)
    for f in F:
        if f["level"] != lv: continue
        end = f["deaths"][0][0] + .01 if f["deaths"] else None; w = drops(f, end); worst = {}; sums = {}
        for (u, m), v in w.items():
            for s, e, d, *r in v:
                worst[u] = max(worst.get(u, 0), d); X[e].append(d); B[e, "8+" if alive(f, s) >= 8 else "4-7" if alive(f, s) >= 4 else "1-3"].append(d)
                sums[u] = max(sums.get(u, 0), r[1] + r[5])
        ents = collections.defaultdict(lambda: [0, 0])
        for u, l in f["life"].items():
            if l[1] - l[0] >= 3 and (end is None or l[0] < end): a = ents[l[2]]; a[0] = max(a[0], worst.get(u, 0)); a[1] = max(a[1], sums.get(u, 0))
        for e, (a, b) in ents.items(): D[e].append(a); S[e].append(b)
    for e in NAME:
        if len(D[e]) < 5: continue
        g = lambda v: "/".join("%.0f" % (x / 1e3) for x in q(v, .5, .75, .9, 1))
        print(f"+{lv} {NAME[e]:13s} fights {len(D[e]):3d}: raw spike mean {st.mean(S[e])/1e3:.0f} | worst drop a fight mean {st.mean(D[e])/1e3:.0f}, 50/75/90/max {g(D[e])} | every window n {len(X[e])} {g(X[e])} |", "; ".join(f"{b} alive n {len(B[e, b])} {g(B[e, b])}" for b in ("1-3", "4-7", "8+")))
