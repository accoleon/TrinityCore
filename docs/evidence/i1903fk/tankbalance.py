#!/usr/bin/env python3
"""The Brewmaster's balance per second from the boss pull to T s (cut at its or its healer's death): what landed before Stagger, what left its health at once and by
Stagger's ticks, what healed it by source. The +24 reference first, then our pulls by carried creatures. Usage: tankbalance.py T REF.json DB:RUNS..."""
import collections, json, sys
sys.path.insert(0, "../i1903ev")
import hoardlib as h
from load import kind, tank_of
T = float(sys.argv[1])
k = next(k for k in json.load(open(sys.argv[2])) if k["level"] == 24); t = tank_of(k); ab = k["abilities"]; P = k["players"]
c = collections.Counter(); hs = collections.Counter(); mx = 0
for e in k["ev"]["DamageTakenF"]:
    if e["type"] != "damage" or str(e["targetID"]) != t or not 0 <= e["t"] < T: continue
    mx = max(mx, e.get("maxHitPoints", 0) if e.get("resourceActor") == 2 else 0)
    if e["abilityGameID"] == 124255: c["tick"] += e.get("amount", 0); continue
    c["landed"] += e.get("amount", 0) + e.get("absorbed", 0); c["at once"] += e.get("amount", 0); c["unmitigated"] += e.get("unmitigatedAmount", 0) or 0; c["hits"] += 1
for e in k["ev"]["HealingF"]:
    if str(e.get("targetID")) != t or not 0 <= e["t"] < T: continue
    who = "self" if str(e.get("sourceID")) == t or str(k["pets"].get(str(e.get("sourceID")))) == t else P.get(str(e.get("sourceID")), P.get(str(k["pets"].get(str(e.get("sourceID")))), "?")).split("-")[1]
    hs[e["type"], who, ab.get(str(e["abilityGameID"]), str(e["abilityGameID"]))] += e.get("amount", 0)
f = lambda v, s=T: f"{v/s/1e3:.0f}k"
print(f"+24 reference 0..{T:.0f} s, tank max health {mx/1e6:.2f}M: " + ", ".join(f"{a} {f(v) if a != 'hits' else v}" for a, v in c.items()))
for ty in ("heal", "absorbed"): print("   ", ty, f(sum(v for a, v in hs.items() if a[0] == ty)), ", ".join(f"{a[1]}:{a[2]} {f(v)}" for a, v in hs.most_common(40) if a[0] == ty and v / T > 3e3))
tot = {}
for spec in sys.argv[3:]:
    con, runs = h.connect(spec)
    for p in h.pulls(con, runs):
        g = next((x for x, s in p["members"].items() if s == "Brew"), None); r = next((x for x, s in p["members"].items() if s == "Resto"), None)
        end = min([T, (p["end"] - p["start"]) / 1000] + [d for d, w, _ in p["deaths"] if w in (g, r)])
        if end < 15: continue
        died = any(w == g and d <= T for d, w, _ in p["deaths"] ) and not any(w == r and d < end for d, w, _ in p["deaths"])
        c = collections.Counter(); src = set(); first = None; last = None
        for ms, x, y, kd, e in h.rows(con, g, p["start"], p["start"] + end * 1000, ("Combat.damage.taken", "Combat.heal.done")):
            if kd.endswith("taken"):
                last = e["max_hp"]
                if e["spell"] == 124255: c["tick"] += e["health_removed"] or e["damage"]
                else:
                    c["landed"] += e["damage"] + e["absorbed"]; c["at once"] += e["health_removed"]; c["staggered"] += e["staggered"]; c["hits"] += 1
                    if e.get("source_entry") in (241808, 241809, 241813, 241814): src.add(e["source_guid"])
        names = {v: a for a, v in p["names"].items()}; me = names[g]
        for w, s in p["members"].items():
            for ms, x, y, kd, e in h.rows(con, w, p["start"], p["start"] + end * 1000, ("Combat.heal.done",)):
                if e["target"] == me: c["heal", "self" if w == g else s] += e["effective"]
        a = tot.setdefault(min(3, len(src)), dict(n=0, sec=0, dead=0, c=collections.Counter(), mx=[])); a["n"] += 1; a["sec"] += end; a["dead"] += died; a["c"] += c; a["mx"].append(last or 0)
for m, a in sorted(tot.items()):
    print(f"ours, {m}{'+' if m == 3 else ''} carried on the tank: {a['n']} pulls, {a['sec']:.0f} s, tank dead before its healer {a['dead']}, max health {sorted(a['mx'])[a['n']//2]/1e6:.2f}M: " +
          ", ".join(f"{x if isinstance(x, str) else ' '.join(x)} {f(v, a['sec']) if x != 'hits' else round(v/a['sec'],2)}" for x, v in a["c"].most_common()))
