"""sync.py: how Rotten Supplies of different Gatherers fall together. A round = hits of different Gatherers, each within 1.5 s of the one before.
Then for pairs of hits of two Gatherers up to D s apart: the share on one member (four non-tanks picked at random alike: 25%)."""
from common import *
G = {"ref": [ref(s) for s in REFS], "ours": [ours(n) for n in P20 + P24]}
for lab, rs in G.items():
    size, span, cover, big = collections.Counter(), [], [], collections.defaultdict(collections.Counter)
    pairs = collections.defaultdict(lambda: [0, 0]); firsts = []
    for r in rs:
        H = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == RS and h[1] != r.tank); R = []
        for h in H:
            if R and h[0] - R[-1][-1][0] < 1.5: R[-1].append(h)
            else: R.append([h])
        for x in R:
            a = len(alive(r, x[0][0], 241813)); size[len(x)] += 1; cover.append((a, len(x)))
            if len(x) > 1: span.append(x[-1][0] - x[0][0]); big[len(x)][max(collections.Counter(h[2] for h in x).values())] += 1
        for i, a in enumerate(H):
            for b in H[i + 1:]:
                d = b[0] - a[0]
                if d > 5: break
                if a[1] != b[1]:
                    k = "0-0.1" if d < .1 else "0.1-0.5" if d < .5 else "0.5-1" if d < 1 else "1-2" if d < 2 else "2-5"; pairs[k][0] += a[2] == b[2]; pairs[k][1] += 1
        # the pack: Gatherers whose first contact lies within 1.5 s; spread of their first casts
        ms = sorted((v[0], m) for m, v in r.mobs.items() if v[2] == 241813); packs = []
        for t, m in ms:
            if packs and t - packs[-1][-1][0] < 3: packs[-1].append((t, m))
            else: packs.append([(t, m)])
        for p in packs:
            f = [min([h[0] for h in H if h[1] == m], default=None) for t, m in p]; f = sorted(x for x in f if x)
            if len(f) > 2: firsts.append((len(f), round(f[-1] - f[0], 1), round(p[-1][0] - p[0][0], 1)))
    print(lab, "rounds by hits", dict(sorted(size.items())), "span s", q(span)); print("   Gatherers alive -> mean hits a round", {a: round(st.mean(n for x, n in cover if x == a), 2) for a in sorted({x for x, _ in cover})})
    print("   most hits on one member, by round size", {k: dict(sorted(v.items())) for k, v in sorted(big.items())}); print("   same member, pairs", {k: f"{v[0]}/{v[1]} = {100 * v[0] / v[1]:.0f}%" for k, v in sorted(pairs.items())})
    print("   packs (Gatherers with a first cast, s between their first and last first cast, s between their contacts)", sorted(firsts))
