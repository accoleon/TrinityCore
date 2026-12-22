"""windows.py: the most damage one non-tank takes from Rotten Supplies, Razor Dive, Feast of Misery, Earth Bolt and Rotten Ground in any 1, 2 and 3 s of a gather, in units of thousands at +24
(hits at the size of the +24 log, whatever the key, mitigation and shields: the number of hits is what differs). By the creatures of the three spell casters alive (Gatherers, Strikers, Spirits, Tenders).
A sample = the worst window of any member per 10 s of the gather with 4 or more creatures alive."""
from common import *
U = {RS: 309, BLEED: 270, FEAST: 309, BOLT: 945, GROUND: 619}
G = {"logs, 8 runs": [ref(s) for s in REFS], "ours +24": [ours(n) for n in P24], "ours +20": [ours(n) for n in P20]}
def samples(r, W, spells=U):
    H = collections.defaultdict(list)
    for h in r.hits:
        if h[2] in spells and h[1] != r.tank: H[h[1]].append((h[0], U[h[2]] * (max(1, round(h[5] / {20: 160, 24: 225}[r.key] / 1e3)) if r.kind == "ours" and h[2] == BLEED else 1)))
    out = []
    for b in range(0, int(r.hoard), 10):
        n = len(alive(r, b + 5)); c = sum(1 for m in alive(r, b + 5) if r.mobs[m][2] in (241813, 241816, 245855, 241814))
        if n < 4: continue
        w = 0
        for v in H.values():
            ts = [t for t, _ in v]
            for i, (t, _) in enumerate(v):
                if b <= t < b + 10: w = max(w, sum(a for _, a in v[i:bisect.bisect_left(ts, t + W)]))
        out.append((n, c, w))
    return out
if __name__ == "__main__":
    for W in (1, 2, 3):
        print(f"\nworst {W} s of a member per 10 s of the gather, k at +24: median / 75th / 90th / 97th / worst")
        for lab, rs in G.items():
            S = [x for r in rs for x in samples(r, W)]
            for lo, hi in ((1, 3), (4, 6), (7, 9), (10, 14)):
                v = [w for n, c, w in S if lo <= c <= hi]
                if len(v) > 5: print(f"  {lab:14s} {lo}-{hi} casters alive, {len(v):3d} samples: {q(v, (.5, .75, .9, .97, 1))}")
