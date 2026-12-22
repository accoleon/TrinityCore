"""Where a mushroom lies when a member touches it after a Spoiled Supplies: seconds from the cast, yards from the boss's place at the cast, from the nearest member then (2 s after the cast) and what a
mushroom 6 to 12 yd round a random member then would show for the same statistic.   usage: touches.py kills.json"""
import collections, json, math, random, statistics as st, sys
S = collections.defaultdict(list); rng = random.Random(3)
def at(rows, t):
    b = min(rows, key=lambda q: abs(q[0] - t), default=None); return b if b and abs(b[0] - t) < 1.5 else None
def add(pos, boss, a, touch, tag):
    o = [q[1:3] for q in (at(p, a + 2) for p in pos.values()) if q]; b = at(boss, a + 1)
    if len(o) < 5 or not b: return
    b = b[1:3]; S[tag + " seconds after the cast"].append(touch[0] - a); S[tag + " from the boss"].append(math.dist(touch[1:3], b)); S[tag + " from the nearest member"].append(min(math.dist(touch[1:3], x) for x in o))
    S[tag + " members from the boss"] += [math.dist(x, b) for x in o]
    p = rng.choice(o); r, f = rng.uniform(6, 12), rng.uniform(0, 6.283); m = (p[0] + r * math.cos(f), p[1] + r * math.sin(f)); S[tag + " drawn 6-12 yd: from the boss"].append(math.dist(m, b)); S[tag + " drawn 6-12 yd: from the nearest"].append(min(math.dist(m, x) for x in o))
if True:
    for K in json.load(open(sys.argv[1])):
        bid = {i for i, g in K["npc"].items() if g == 241812}; pos = {i: sorted(q for k, v in K["pos"].items() if k.split(".")[0] == i for q in v) for i in K["players"]}; boss = sorted(q for k, v in K["pos"].items() if k.split(".")[0] in bid for q in v)
        ticks = collections.defaultdict(list)
        for e in K["taken"]:
            if e["abilityGameID"] == 1234846 and str(e["targetID"]) in pos: ticks[str(e["targetID"])].append(e)
        for a in [e["t"] for e in K["ecasts"] if e["abilityGameID"] == 1234233]:
            for v in ticks.values():
                last = None
                for e in sorted(v, key=lambda e: e["t"]):
                    if a <= e["t"] <= a + 20 and (last is None or e["t"] - last > 2.7) and e.get("x"): add(pos, boss, a, (e["t"], e["x"] / 100, e["y"] / 100), "retail")
                    last = e["t"]
for k, v in S.items(): v.sort(); print(f"{k:45} n {len(v):4d}  10/50/90% ", *(f"{v[int(q * len(v))]:5.1f}" for q in (.1, .5, .9)))
