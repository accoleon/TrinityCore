"""Who touches the mushrooms in the references: each touch (the first tick, or a tick whose stack is higher) by role, how many a channel by one member, how long before the next bellow lands, and the toucher's
health.   usage: soakers.py kills.json"""
import collections, json, math, statistics as st, sys
from ledger_ref import role
T = collections.Counter(); per = collections.Counter(); hp = collections.defaultdict(list); far = collections.defaultdict(list); mx = collections.defaultdict(list); chan = 0
for K in json.load(open(sys.argv[1])):
    if K["level"] < 14: continue
    pl = K["players"]; spike = collections.defaultdict(list)
    for e in K["taken"]:
        if e["abilityGameID"] == 1235405 and e.get("unmitigatedAmount"): spike[str(e["targetID"])].append(e["unmitigatedAmount"])
    top = max((a for v in spike.values() for a in v), default=1)
    pos = {i: sorted(q for k, v in K["pos"].items() if k.split(".")[0] == i for q in v) for i in pl}
    for a in [e["t"] for e in K["ecasts"] if e["abilityGameID"] == 1234233]:
        chan += 1
        for i in pl:
            one = max(spike[i]) if spike[i] else top; last = -99; s = 0; n = 0
            home = min(pos[i], key=lambda q: abs(q[0] - a - 1))
            for e in sorted((e for e in K["taken"] if e["abilityGameID"] == 1234846 and str(e["targetID"]) == i and a <= e["t"] <= a + 21), key=lambda e: e["t"]):
                k = max(1, round((e.get("unmitigatedAmount") or 0) / one)); new = k if e["t"] - last > 2.7 else max(0, k - s)
                if new:
                    n += new; T[role(pl[i]), "level 20+" if K["level"] >= 20 else "below"] += new
                    if e.get("hitPoints") and e.get("x"): hp[role(pl[i])].append((e["hitPoints"] + (e.get("amount") or 0)) / e["maxHitPoints"]); far[role(pl[i])].append(math.dist((e["x"] / 100, e["y"] / 100), home[1:3]))
                last, s = e["t"], k
            per[role(pl[i]), min(n, 9)] += 1
print(chan, "channels; touches", dict(T))
for r in ("tank", "healer", "dealer"):
    q = sorted(far[r]); print(f"{r}: touches a channel and member {sorted((k, v) for (x, k), v in per.items() if x == r)}; health at the touch median {st.median(hp[r]):.0%}, lowest tenth {sorted(hp[r])[len(hp[r]) // 10]:.0%}; yards from its place at the cast 50/90% {q[len(q) // 2]:.0f} {q[int(.9 * len(q))]:.0f}")
