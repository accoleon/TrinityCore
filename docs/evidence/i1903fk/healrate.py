#!/usr/bin/env python3
"""The healer's effective healing on the tank per second by the tank's missing health, in the first T s of The Hoardmonger with both alive: the +24 reference, then our
pulls. Usage: healrate.py T REF.json DB:RUNS..."""
import collections, json, sys
sys.path.insert(0, "../i1903ev")
import hoardlib as h
from load import tank_of
T = float(sys.argv[1]); B = [0, .1, .2, .3, .4, .5, .6, .8, 1.01]
def table(name, series):
    n = collections.Counter(); v = collections.Counter()
    for hp, heal in series:
        b = max(i for i in range(len(B) - 1) if 1 - hp >= B[i]); n[b] += 1; v[b] += heal
    print(f"{name}: " + ", ".join(f"missing {100*B[b]:.0f}-{100*B[b+1]:.0f}%: {v[b]/n[b]/1e3:.0f}k/s ({n[b]} s)" for b in range(len(B) - 1) if n[b]))
k = next(k for k in json.load(open(sys.argv[2])) if k["level"] == 24); t = tank_of(k); hp = {}; heal = collections.Counter(); r = [i for i, s in k["players"].items() if "Shaman" in s][0]
for e in k["ev"]["DamageTakenF"]:
    if str(e["targetID"]) == t and e.get("resourceActor") == 2 and e.get("maxHitPoints"): hp.setdefault(int(e["t"]), []).append(e["hitPoints"] / e["maxHitPoints"])
for e in k["ev"]["HealingF"]:
    if str(e.get("targetID")) == t and (str(e.get("sourceID")) == r or str(k["pets"].get(str(e.get("sourceID")))) == r): heal[int(e["t"])] += e.get("amount", 0)
table("+24 reference", [(sum(hp[s]) / len(hp[s]), (heal[s] + heal[s + 1]) / 2) for s in range(0, int(T)) if s in hp])
for spec in sys.argv[3:]:
    con, runs = h.connect(spec); out = []
    for p in h.pulls(con, runs):
        g = next((x for x, s in p["members"].items() if s == "Brew"), None); r = next((x for x, s in p["members"].items() if s == "Resto"), None)
        end = int(min([T, (p["end"] - p["start"]) / 1000] + [d for d, w, _ in p["deaths"] if w in (g, r)])); hp = {}; heal = collections.Counter()
        me = {v: a for a, v in p["names"].items()}[g]
        for ms, x, y, kd, e in h.rows(con, g, p["start"], p["start"] + end * 1000, ("Combat.damage.taken",)): hp.setdefault(int((ms - p["start"]) / 1000), []).append(e["hp"] / max(1, e["max_hp"]))
        for ms, x, y, kd, e in h.rows(con, r, p["start"], p["start"] + end * 1000, ("Combat.heal.done",)):
            if e["target"] == me: heal[int((ms - p["start"]) / 1000)] += e["effective"]
        out += [(sum(hp[s]) / len(hp[s]), (heal[s] + heal[s + 1]) / 2) for s in range(0, end - 1) if s in hp]
    table(spec.split("/")[-1], out)
