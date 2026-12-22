"""Where the seven +24 parties stand during the Furies: distance to Nalorakk (yd) of the tank, of the member an Echo stops on and of the others, how far each member walks, and what each
member presses. usage: ref_positions.py fury.json [-v]"""
import json, sys, bisect, collections as C, statistics as S, math
D = json.load(open(sys.argv[1])); v = "-v" in sys.argv
TANK = {"Rq8vjW6TXLaMwYPA": "Monk", "36Q9x2WAbDnG4rBv": "Monk", "nMqTCFLx9XH31vG6": "DeathKnight"}
HEAL = {"Paladin", "Shaman"}
agg = C.defaultdict(list); casts = C.Counter(); auras = C.Counter(); hp = C.defaultdict(list)

for n, f in enumerate(D):
    P = {int(k): s for k, s in f["P"].items()}; tk = TANK.get(f["code"], "Druid"); nal = [int(k) for k, a in f["A"].items() if a[1] == 246404]
    pos = C.defaultdict(list)
    for e in f["ev"]:
        if "x" not in e: continue
        who = e["sourceID"] if e.get("resourceActor") == 1 else e["targetID"]
        if e.get("resourceActor") == 2 and e.get("targetInstance"): who = (who, e["targetInstance"])
        pos[who].append((e["timestamp"], e["y"] / 100, -e["x"] / 100))
    for w in pos: pos[w].sort()
    def at(w, t):
        L = pos.get(w); 
        if not L: return None
        i = bisect.bisect(L, (t,)); c = [L[j] for j in (i - 1, i) if 0 <= j < len(L)]
        b = min(c, key=lambda q: abs(q[0] - t)); return (b[1], b[2]) if abs(b[0] - t) < 700 else None
    T = [p for p, s in P.items() if s == tk][0]; t0 = f["hits"][0]["timestamp"]; t1 = f["hits"][-1]["timestamp"]
    if v: print("\n", f["code"], n % 3 + 1, "Echoes", len(f["hits"]), "Nalorakk", at(nal[0], t0), at(nal[0], t1))
    last = {}
    for h in f["hits"]:
        if "hitPoints" not in h: continue
        t = h["timestamp"]; b = at(nal[0], t) or at(nal[0], t0)
        if not b: continue
        here = {p: at(p, t) for p in P}; d = {p: math.dist(q, b) for p, q in here.items() if q}
        role = lambda p: "tank" if p == T else P[p]
        w = h["targetID"]
        hp["tank" if w == T else "other"].append((100 * h["hitPoints"] / h["maxHitPoints"], 100 * (h.get("amount", 0) + h.get("absorbed", 0)) / h["maxHitPoints"]))
        if w in last and w != T: agg["gap other"].append((t - last[w]) / 1000)
        last[w] = t
        if T in d: agg["tank to Nalorakk"].append(d[T])
        if w in d: agg["hit member to Nalorakk"].append(d[w])
        for p in d:
            if p not in (w, T): agg["others to Nalorakk"].append(d[p])
        if here.get(w) and here.get(T) and w != T: agg["hit member to tank"].append(math.dist(here[w], here[T]))
        if v: print(f"  {(t-t0)/1000:5.1f} hit {role(w):11} hp {100*h['hitPoints']/h['maxHitPoints']:3.0f}%", {role(p): (round(here[p][0] - b[0], 1), round(here[p][1] - b[1], 1)) for p in d})
    for p in P:
        L = [q for q in pos[p] if t0 - 1000 <= q[0] <= t1]; agg["walk " + ("tank" if p == T else "other")].append(sum(math.dist(a[1:], b[1:]) for a, b in zip(L, L[1:])))
    for e in f["ev"]:
        if e["dt"] == "Casts" and e["type"] == "cast" and e["sourceID"] in P and t0 - 5000 <= e["timestamp"] <= t1: casts[(P[e["sourceID"]], e["abilityGameID"])] += 1
for k, x in agg.items(): x.sort(); print(f"{k}: n {len(x)} median {S.median(x):.1f}, tenth {x[len(x)//10]:.1f}, ninetieth {x[len(x)*9//10]:.1f}")
for k, x in hp.items(): print(k, "health after a hit, %: median", round(S.median(a for a, b in x)), "tenth", round(sorted(a for a, b in x)[len(x)//10]), "| hit with its absorbs, %: median", round(S.median(b for a, b in x)))
json.dump(sorted([(c, a, n) for (c, a), n in casts.items()]), open("casts.json", "w"))
