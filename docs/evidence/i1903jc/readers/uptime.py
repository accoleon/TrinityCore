"""uptime.py DB RUN [LIMIT]: per dealer and 5 s of Nalorakk's 65 s cycle, damage to him per second alive (thousands), yards from him at the median, and the movement owner that held the
dealer most, over the first LIMIT (130) seconds of each pull."""
import sys, os, collections as C, statistics as S, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
lim = float(sys.argv[3]) if len(sys.argv) > 3 else 130
D = C.defaultdict(float); A = C.defaultdict(float); Y = C.defaultdict(list); O = C.defaultdict(C.Counter)
for p in load(sys.argv[1], int(sys.argv[2]), "Nalorakk"):
    dead = C.defaultdict(list)
    for t, g, k, ty, x, y, d in p["ev"]:
        if k == "Combat.death" and ty in ("died", "revived", "resurrected"): dead[g].append((t, ty == "died"))
    boss = []
    own = {}
    for t, g, k, ty, x, y, d in p["ev"]:
        if k == "Combat.damage" and ty == "done" and d.get("target_entry") == 246404 and 0 <= t < lim: D[role(p, g), int(t % 65 // 5)] += d.get("amount") or 0
        if d.get("victim_yd") is not None and k == "Combat.spacing" and 0 <= t < lim: Y[role(p, g), int(t % 65 // 5)].append(d["victim_yd"])
        if k == "Movement.owner" and 0 <= t < lim:
            if ty == "claim": own[g] = (d.get("owner"), t)
            elif ty == "release" and g in own:
                w, s = own.pop(g); q = s
                while q < t: O[role(p, g), int(q % 65 // 5)][w] += min(.25, t - q); q += .25
    for g in p["who"]:
        dt = sorted(dead[g]); q = 0
        while q < min(lim, p["len"]):
            st = [w for u, w in dt if u <= q]
            if not (st and st[-1]): A[role(p, g), int(q % 65 // 5)] += .5
            q += .5
for r in ("Arms", "Feral", "Outlaw", "Brew", "Resto"):
    print(r, "| all", round(sum(v for (a, b), v in D.items() if a == r) / 1e3 / max(1, sum(v for (a, b), v in A.items() if a == r))))
    print("   ", " ".join(f"{b*5:>2}s:{D[r,b]/1e3/max(1,A[r,b]):.0f}k/{(S.median(Y[r,b]) if Y[r,b] else -1):.0f}yd/{','.join(f'{w}{v/max(1,A[r,b])*100:.0f}' for w, v in O[r,b].most_common(3))}" for b in range(13)))
