#!/usr/bin/env python3
"""Damage a second per spec in the first 100 s of The Hoardmonger (boss and carried creatures), by 0-10, 10-40, 40-70, 70-100 s, with the creatures alive and the share on the boss: the
references, then our pulls (median of the pulls whose member lives the window). Usage: damage100.py REF.json DB:RUNS..."""
import collections, json, sys
sys.path.insert(0, "../i1903ev")
import hoardlib as h
from load import kind, tank_of, KIND
W = [(0, 10), (10, 40), (40, 70), (70, 100)]
def alive(spans, a, b): return sum(max(0, min(b, y) - max(a, x)) for x, y in spans) / (b - a)
for k in sorted(json.load(open(sys.argv[1])), key=lambda k: k["level"]):
    life = {}; dmg = collections.Counter(); pets = k.get("pets", {})
    for e in k["ev"]["DamageDoneF"]:
        q = kind(k, e.get("targetID"))
        if not q: continue
        life.setdefault((q, e.get("targetInstance", 0)), [e["t"], e["t"]])[1] = e["t"]
        s = str(e["sourceID"]); s = str(pets.get(s, s))
        for w, (a, b) in enumerate(W):
            if a <= e["t"] < b: v = e.get("amount", 0) + e.get("absorbed", 0); dmg[s, w] += v; dmg[s, w, q] += v
    print(f"\nreference +{k['level']}: creatures alive with the boss " + " ".join(f"{alive([v for q, v in life.items()], a, b):.1f}" for a, b in W))
    for s, name in k["players"].items(): print(f"  {name:22s}" + " | ".join(f"{dmg[s,w]/(b-a)/1e3:5.0f}k boss {100*dmg[s,w,'boss']/max(1,dmg[s,w]):3.0f}%" for w, (a, b) in enumerate(W)))
    print(f"  {'party':22s}" + " | ".join(f"{sum(dmg[s,w] for s in k['players'])/(b-a)/1e6:5.2f}M          " for w, (a, b) in enumerate(W)))
tot = collections.defaultdict(list); cnt = collections.defaultdict(list)
for spec in sys.argv[2:]:
    con, runs = h.connect(spec)
    for p in h.pulls(con, runs):
        life, dmg, first = {}, collections.Counter(), {}
        for t, g, s in p["deaths"]: first.setdefault(g, t)
        for g, sp in p["members"].items():
            for t, x, y, kk, e in h.rows(con, g, p["start"], p["end"], ("Combat.damage.done",)):
                q = KIND.get(e.get("target_entry")); s = (t - p["start"]) / 1000
                if not q: continue
                life.setdefault(e.get("target_guid"), [q, s, s])[2] = s
                for w, (a, b) in enumerate(W):
                    if a <= s < b: dmg[sp, w] += e["amount"]; dmg[sp, w, q] += e["amount"]
        c = sum(v[0] != "boss" for v in life.values()); c = 0 if not c else 3 if c >= 3 else 2; end = (p["end"] - p["start"]) / 1000
        for w, (a, b) in enumerate(W):
            if end >= b: cnt[c, w].append(alive([(x, y) for q, x, y in life.values()], a, b))
            for g, sp in p["members"].items():
                if end >= b and first.get(g, 1e9) >= b: tot[c, sp, w].append((dmg[sp, w] / (b - a), dmg[sp, w, "boss"] / max(1, dmg[sp, w])))
med = lambda v: sorted(v)[len(v) // 2]
for c in (0, 2, 3):
    print(f"\nours, {('none', '', 'one or two', 'three or more')[c]} carried: creatures alive with the boss " + " ".join(f"{med(cnt[c,w]):.1f} (n{len(cnt[c,w])})" if cnt[c, w] else "-" for w in range(4)))
    for sp in ("Arms", "Feral", "Outlaw", "Resto", "Brew"):
        print(f"  {sp:22s}" + " | ".join(f"{med([x[0] for x in v])/1e3:5.0f}k boss {100*med([x[1] for x in v]):3.0f}%" if (v := tot[c, sp, w]) else "    -          " for w in range(4)))
