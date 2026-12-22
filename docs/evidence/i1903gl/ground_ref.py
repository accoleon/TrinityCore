"""ground_ref.py: the logged applications of Rotten Ground ('cast' of 1297701 by a Gatherer at a member) in the eight stored runs:
seconds from the throw that made the pool to its first application; members put under two pools at once and how many tick on them; seconds from an application to the tick."""
from common import *
lead, pair, ticks, wait, per = [], 0, collections.Counter(), [], []
for s in REFS:
    r = ref(s); T = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == RS); A = sorted((c[0], c[2], c[5]) for c in r.d["casts"] if c[4] == GROUND and c[5] in r.role)
    G = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == GROUND)
    for t, m, v in T:
        n = [a for a in A if a[1] == m and 0 <= a[0] - t < 8 and a[2] == v]
        if n: lead.append(n[0][0] - t)
    for t, m, v in G:
        b = [a for a in A if a[1] == m and a[2] == v and a[0] < t - .3]; wait += [t - b[-1][0]] if b else []
    # a member whose application of one Gatherer's pool follows another Gatherer's within 0.8 s, and that member then takes a tick within 2 s
    for i, a in enumerate(A):
        for b in A[i + 1:]:
            if b[0] - a[0] > .8: break
            if a[2] == b[2] and a[1] != b[1]:
                k = [g for g in G if g[2] == a[2] and b[0] < g[0] < b[0] + 1.45]; pair += 1; ticks[len({g[1] for g in k}), "within 0.1 s" if len(k) > 1 and k[1][0] - k[0][0] < .1 else ""] += 1
print("throw to the pool's first application on its own victim, s", q(lead, (0, .1, .5, .9)), len(lead)); print("application to tick of the same Gatherer's pool, s", q(wait), len(wait))
print("two pools applied on one member within 0.8 s:", pair, "times; different pools that then tick on it within 1.45 s:", dict(ticks))
