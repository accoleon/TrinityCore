"""The healer's mana: percent at each half minute, mana spent by spell, the rest of the change as gain. usage: mana.py REF_POS_JSON DB RUN ID,ID..."""
import sys, os, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903dv"))
from ref_geometry import Run
from ours import load, role
def show(name, l, S, cost, names):
    S.sort(); m = {}
    for t, v in S: m[int(t // 15 * 15)] = round(v)
    first, last = S[0], S[-1]; mx = 0
    spent = sum(v for v in cost.values()) if cost else 0
    print(f"== {name} {l:.0f} s: % " + " ".join(f"{k}:{v}" for k, v in sorted(m.items())))
    if cost: print(f"   spent {spent:.0f} % of the pool = {spent/l*60:.0f} % a minute, gained {(last[1]-first[1]+spent)/(last[0]-first[0])*60:.0f} % a minute; by spell (% , casts): " + ", ".join(f"{names.get(s, s)} {v:.0f}/{n[s]}" for s, v in cost.most_common(12)))
r = Run(sys.argv[1]); names = {a.get("gameID"): a.get("name") for a in r.d["abilities"]}
h = next(p for p in r.players if r.n(p) == "Shaman"); S = []; cost = C.Counter(); n = C.Counter()
for e in r.ev:
    if e.get("sourceID") == h and e.get("resourceActor") == 1 and 0 <= r.t(e) <= r.len:
        for q in e.get("classResources", []):
            if q["type"] == 0:
                S.append((r.t(e), 100 * q["amount"] / q["max"]))
                if e["dt"] == "CastsF" and e["type"] == "cast" and q.get("cost"): cost[e["abilityGameID"]] += 100 * q["cost"] / q["max"]; n[e["abilityGameID"]] += 1
show("reference", r.len, S, cost, names)
for p in load(sys.argv[2], int(sys.argv[3]), "Sentinel of Winter", ("Combat.rotation",), [int(x) for x in sys.argv[4].split(",")]):
    S = []; cost = C.Counter(); n = C.Counter()
    for t, g, f, ty, x, y, d in p["ev"]:
        if ty != "cast_verified" or role(p, g) != "Resto" or not 0 <= t <= p["len"]: continue
        a, b, m = d.get("power_before"), d.get("power_after"), d.get("power_max") or 273000
        if d.get("power_type") not in (0, "0", None, "mana"): continue
        if a is not None: S.append((t, 100 * a / m))
        if d.get("power_cost") is not None: cost[d["spell"]] += 100 * d["power_cost"] / m; n[d["spell"]] += 1
        elif a is not None and b is not None and a > b: cost[d["spell"]] += 100 * (a - b) / m; n[d["spell"]] += 1
    if S: show(f"{p['tag']} {p['result']}", p["len"], S, cost, names)
