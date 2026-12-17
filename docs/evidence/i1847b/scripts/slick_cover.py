"""For each puddle radius r: per fight and twin, the fewest discs of radius r (centres on a 0.5-yd grid) that hold every
point known inside that twin's Noxious Slick while holding at most `tol` clean samples (greedy set cover), as in
slick_fit.py. Prints per r the per-twin disc counts and the points no clean-free disc can hold."""
import json, sys, math, collections
d = json.load(open(sys.argv[1])); tol = int(sys.argv[2]) if len(sys.argv) > 2 else 0
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)
data = []
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    track = collections.defaultdict(list)
    for e in f["dmg"]:
        if e.get("x") is None or e.get("resourceActor") != 2: continue
        track[e["targetID"]].append((T(e["timestamp"]), *P(e)))
    iv = collections.defaultdict(list); open_ = {}
    for e in sorted(f["slick_debuffs"], key=lambda e: e["timestamp"]):
        k = (e["targetID"], e["sourceID"])
        if e["type"] == "applydebuff": open_[k] = T(e["timestamp"])
        elif e["type"] == "removedebuff" and k in open_: iv[e["targetID"]].append((open_.pop(k), T(e["timestamp"])))
    for k, s in open_.items(): iv[k[0]].append((s, 999))
    apps = [e for e in f["slick_debuffs"] if e["type"] == "applydebuff"]
    first = min(T(e["timestamp"]) for e in apps)
    clean = [(x, y) for pid, tr in track.items() for (t, x, y) in tr
             if first + 0.5 <= t <= 190 and not any(a - 0.3 <= t <= b + 0.3 for a, b in iv.get(pid, []))]
    for src in sorted({e["sourceID"] for e in apps}):
        ins = [P(e) for e in f["dmg"] if e.get("abilityGameID") == 1309471 and e.get("sourceID") == src and e.get("x") is not None]
        for e in apps:
            if e["sourceID"] != src: continue
            t = T(e["timestamp"])
            c = min(track.get(e["targetID"], []), key=lambda s: abs(s[0] - t), default=None)
            if c and abs(c[0] - t) <= 0.25: ins.append((c[1], c[2]))
        if ins: data.append((f"{f['code']}#{f['fight']}/{src}", sorted(set((round(x, 1), round(y, 1)) for x, y in ins)), clean))
for r in (2.0, 3.0, 4.0, 5.0, 6.0, 8.0):
    counts = []; unheld = 0
    for name, ins, clean in data:
        grid = [(640 + 0.5 * i, -25 + 0.5 * j) for i in range(100) for j in range(100)]
        cand = []
        for c in grid:
            if sum(math.dist(c, p) <= r for p in clean) > tol: continue
            cov = frozenset(k for k, p in enumerate(ins) if math.dist(c, p) <= r)
            if cov: cand.append(cov)
        left = set(range(len(ins))); n = 0
        while left:
            best = max(cand, key=lambda s: len(s & left), default=frozenset())
            if not best & left: break
            left -= best; n += 1
        unheld += len(left); counts.append(n + len(left))
    print(f"r {r:3.0f}: discs per twin {counts}  total {sum(counts)} over {len(data)} twins (mean {sum(counts)/len(data):.1f}); inside points no clean-free disc holds: {unheld}")
