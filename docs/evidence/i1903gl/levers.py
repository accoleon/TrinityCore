"""levers.py: on top of the server's corrected Rotten Ground (ground + delay; the recorded picks), how many of the 28 first deaths each single change prevents in the replay, and how many each needs last."""
from replay import *
K = [Key(n) for n in P20 + P24]
def base(k): return hitlist(k, "+delay", None)
def spirit(k, s):   # Feast and swings of a Spirit older than s seconds
    b = {m: v[0] for m, v in k.r.mobs.items() if v[2] == 245855}; return [h for h in base(k) if not (h[3] in b and h[0] > b[h[3]] + s)]
def pool(k):         # no second tick of a stay
    o, last = [], {}
    for h in base(k):
        if h[2] == GROUND:
            j = h[0] - last.get(h[1], -9) < 1.6; last[h[1]] = h[0]
            if j: continue
        o.append(h)
    return o
def scale(k, sp, f):
    o = []
    for h in base(k):
        if h[2] in sp:
            n = h[:]; n[4] = h[4] * f; n[9] = [None] * 11; o.append(n)
            n[5] = n[10] = 0; n[10] = h[10] * f if h[8] else 0
        else: o.append(h)
    return o
def young(k, own):   # no tick of a pool younger than 3.2 s (own: on the throw's victim only): it left in the second before the pool opens
    T = sorted((h[0], h[3], h[1]) for h in k.hits if h[2] == RS); o = []
    for h in base(k):
        if h[2] == GROUND:
            th = [x for x in T if x[1] == h[3] and x[0] <= h[0]]
            if th and h[0] - th[-1][0] < 3.2 and (not own or th[-1][2] == h[1]): continue
        o.append(h)
    return o
V = {"none": base, "no second tick of a pool": pool, "pool announced: its victim gone": lambda k: young(k, 1), "pool announced: all gone": lambda k: young(k, 0), "no Rotten Ground": lambda k: [h for h in base(k) if h[2] != GROUND], "no Earth Bolt": lambda k: [h for h in base(k) if h[2] != BOLT], "Spirit dead at 75 s": lambda k: spirit(k, 75), "Spirit dead at 51 s": lambda k: spirit(k, 51),
 "no Feast": lambda k: [h for h in base(k) if h[2] != FEAST], "no Razor Dive": lambda k: [h for h in base(k) if h[2] != BLEED], "no Rotten Supplies": lambda k: [h for h in base(k) if h[2] != RS], "no swings": lambda k: [h for h in base(k) if h[2] != 0], "spells -10%": lambda k: scale(k, set(U_), .9), "spells -20%": lambda k: scale(k, set(U_), .8), "spells -30%": lambda k: scale(k, set(U_), .7)}
U_ = {RS, BLEED, FEAST, BOLT, GROUND}
R = {v: [] for v in V}
for v, f in V.items():
    new = 0
    for k in K: a, s, n = judge(k, f(k)); R[v] += [(k.n, round(t)) for t, g in s]; new += len(n)
    print(f"{v:26s} saved {len(R[v]):2d}, more than the server fix: {' '.join(a + str(b) for a, b in R[v] if (a, b) not in R['none'])}", f"new {new}" if new else "")
