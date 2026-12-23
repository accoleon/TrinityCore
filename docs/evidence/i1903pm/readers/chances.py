"""Moments the healer could begin Holy Light for a known strike, ours: a member at 90 % or more, every listed member at 90 % or more, a cast
projected to take PCT or more of its health within the look-ahead (2.5 s); one a 3 s window. How many of them it then really lost 15 % or
more in 2.6 s, and what the healer cast in that time."""
from lib import *
for pct in (20, 30, 40):
    n = hit = mins = 0; did = collections.Counter(); per = []
    for P in parties():
        h = our_healer(P); names = {m["name"]: g for g, m in P.members.items()}; R = kinds(P, h, "heal", "projection", P.start, P.last)
        T = {g: [(t, 100 * x["health_removed"] / x["max_hp"]) for t, _, x in kinds(P, g, "damage", "taken", P.start, P.last)] for g in P.members}
        K = [(t, x["spell"]) for t, _, x in kinds(P, h, "rotation", ("cast_verified",), P.start, P.last)]
        ev = collections.defaultdict(list); last = 0; k = 0
        for t, _, x in R: ev[t // 100].append((t, x))
        for b in sorted(ev):
            t = ev[b][0][0]
            if t - last < 3000 or min(x["now_pct"] for _, x in ev[b]) < 90: continue
            m = [x for _, x in ev[b] if x["cast_pct"] >= pct and x["member"] in names]
            if not m: continue
            last = t; k += 1; g = names[max(m, key=lambda x: x["cast_pct"])["member"]]
            hit += sum(l for u, l in T[g] if t < u <= t + 2600) >= 15
            for u, s in K:
                if t < u <= t + 2600: did[s] += 1
        n += k; per.append(k)
    print(f"strike of {pct} % or more: {n} moments in eight keys {per}, the member then lost 15 % or more: {hit}; casts verified then {did.most_common(8)}")
