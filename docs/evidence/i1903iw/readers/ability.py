"""ability.py REF.pkl BEFORE.pkl AFTER.pkl: per member the abilities by the difference to the reference before: casts and damage (M) on the first Spirit from -10 to +31 s, the reference | before | after (medians of six), then the seconds 0..31 its single-target strikes hit it."""
from common import *
from names import N as DB2
R, B, A = [pickle.load(open(p, "rb")) for p in sys.argv[1:4]]; AB = R["abil"]
nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s) or str(s)
def tab(P):
    k = next((x[5] for x in sorted(P["done"], key=lambda x: x[0]) if x[4] == SPIRIT and x[0] > -15), None); D = C.defaultdict(lambda: [0, 0.0])
    for x in P["done"]:
        if -10 <= x[0] < 31 and x[5] == k: D[x[1], nm(x[2])][1] += x[3] / 1e6
    for x in P["casts"]:
        if -10 <= x[0] < 31: D[x[1], nm(x[2])][0] += 1
    return D
r, b, a = tab(R), [tab(P) for P in B.values()], [tab(P) for P in A.values()]
for m in ("tank", "Feral", "Arms", "Outlaw"):
    tot = lambda D: sum(v[1] for k, v in D.items() if k[0] == m)
    print(f"\n| {m}: on the Spirit {tot(r):.1f}M | {med([tot(x) for x in b]):.1f}M | {med([tot(x) for x in a]):.1f}M |\n|---|---|---|")
    g = lambda L, k, i: med([x[m, k][i] if (m, k) in x else 0 for x in L])
    keys = sorted({k[1] for D in [r] + b + a for k in D if k[0] == m}, key=lambda k: g(b, k, 1) - g([r], k, 1))[:7]
    for k in keys: print(f"| {k} {g([r],k,0)} casts {g([r],k,1):.2f}M | {g(b,k,0):g} casts {g(b,k,1):.2f}M | {g(a,k,0):g} casts {g(a,k,1):.2f}M |")
