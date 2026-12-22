"""radius.py: the pool's reach in the logs: yards from where the throw's victim stood at the hit to a member when the Gatherer's pool is first applied to it (positions within 0.25 s of both moments), and of members that stood near a pool for the
second around its opening without an application."""
from common import *
D, N = [], collections.Counter()
def pos(r, g, t, w=.25):
    v = r.feet[g]; i = bisect.bisect(v, (t,)); c = [x for x in v[max(0, i - 1):i + 1] if abs(x[0] - t) < w]; return min(c, key=lambda x: abs(x[0] - t))[1:] if c else None
for s in REFS:
    r = ref(s); A = sorted((c[0], c[2], c[5]) for c in r.d["casts"] if c[4] == GROUND and c[5] in r.role)
    for h in r.hits:
        if h[2] != RS or not h[10]: continue
        for g in r.role:
            p = pos(r, g, h[0] + 1.03)
            if not p: continue
            d = ((p[0] - h[10]) ** 2 + (p[1] - h[11]) ** 2) ** .5; on = any(a[1] == h[3] and a[2] == g and .95 < a[0] - h[0] < 1.2 for a in A); N[min(int(d), 12), on] += 1
print("yards from the hit's spot to a member 1.03 s later: members with / without the pool applied"); [print(f"  {d}-{d + 1}: {N[d, True]} / {N[d, False]}") for d in range(13)]
