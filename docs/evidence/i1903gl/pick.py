"""pick.py: whom Rotten Supplies picks. By seconds since the last Rotten Supplies of any Gatherer on that member: hits, and the number a uniform pick among the four living non-tanks would give.
Also by the distance from the member to the Gatherers' other victims, whether the member already carried Rotten Ground, and shares by role."""
from common import *
G = {"ref": [ref(s) for s in REFS], "ours": [ours(n) for n in P20 + P24]}
B = [0, .1, .5, 1, 2, 3, 5, 8, 12, 17, 99]
for lab, rs in G.items():
    got, exp, same_g, role = collections.Counter(), collections.Counter(), [0, 0], collections.Counter()
    for r in rs:
        H = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == RS and h[1] != r.tank); non = [g for g in r.role if g != r.tank]; last = {g: -99 for g in non}
        for t, m, v in H:
            role[r.role[v].split("-")[-1]] += 1
            for g in non:
                b = next(i for i in range(len(B) - 1) if t - last[g] < B[i + 1] or i == len(B) - 2); exp[b] += 1 / len(non); got[b] += g == v
            last[v] = t
    print(lab, "hits by seconds since the member's last: ", "  ".join(f"{B[b]}-{B[b + 1]}: {got[b]} of {exp[b]:.0f}" for b in sorted(exp))); print("   ", dict(role))
