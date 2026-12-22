#!/usr/bin/env python3
"""Our archived Hoardmonger pulls: carried creatures with first and last hit (s from the pull), kills, per member and window the damage a second and
the share on the boss, the tank's landed damage by source (damage + absorbed without Stagger's ticks) and its lowest health. Usage: ours.py DB:RUN,RUN [--all]"""
import collections, json, sys
sys.path.insert(0, "../i1903ev")
import hoardlib as h
KIND = {241812: "boss", 241809: "yearling", 241814: "tender", 241813: "gatherer", 241808: "matriarch"}
W = [(0, 10), (10, 40), (40, 70)]
con, runs = h.connect(sys.argv[1]); tot = collections.defaultdict(list)
for p in h.pulls(con, runs):
    life, dmg, kill = {}, collections.Counter(), {}
    first = {}
    for t, g, s in p["deaths"]: first.setdefault(g, t)
    for g, spec in p["members"].items():
        for t, x, y, k, e in h.rows(con, g, p["start"] - 40000, p["end"], ("Combat.damage.done",)):
            q = KIND.get(e.get("target_entry")); s = (t - p["start"]) / 1000
            if not q: continue
            life.setdefault((e.get("target_guid") or "?")[-6:], [q, s, s]); l = life[(e.get("target_guid") or "?")[-6:]]; l[1] = min(l[1], s); l[2] = max(l[2], s)
            if e.get("killed"): kill[(e.get("target_guid") or "?")[-6:]] = s
            for w, (a, b) in enumerate(W):
                if a <= s < b: dmg[spec, w] += e["amount"]; dmg[spec, w, q] += e["amount"]
    T = next((g for g, s in p["members"].items() if s == "Brew"), None); r = collections.Counter(); low = 1.0
    for t, x, y, k, e in h.rows(con, T, p["start"], p["start"] + 70000, ("Combat.damage.taken",)):
        low = min(low, e["hp"] / max(1, e["max_hp"]))
        if e["spell"] != 124255: r["boss" if e.get("source_entry") == 241812 or e.get("source") == "The Hoardmonger" else "pack"] += e["damage"] + e["absorbed"]
    c = [v for v in life.values() if v[0] != "boss"]
    if "--all" not in sys.argv and not c: continue
    end = min(70, (p["end"] - p["start"]) / 1000)
    print(f"pull {p['id']} {p['party']} {(p['end']-p['start'])/1000:.0f} s boss {p['boss_end']:.0f}% carried {len(c)}: " + ", ".join(f"{v[0]} {v[1]:.0f}..{v[2]:.0f}{'+' if i in kill else ''}" for i, v in sorted(life.items(), key=lambda x: x[1][2]) if v[0] != "boss"),
          f"| tank landed boss {r['boss']/end/1e6:.2f} pack {r['pack']/end/1e6:.2f} M/s low {100*low:.0f}% | first deaths", [(p["members"][g][:5], round(t)) for g, t in sorted(first.items(), key=lambda x: x[1])][:5])
    for spec in ("Arms", "Feral", "Outlaw", "Resto", "Brew"):
        g = next((g for g, s in p["members"].items() if s == spec), None)
        print(f"    {spec:7s}" + " | ".join(f"[{a}..{b}] {dmg[spec,w]/(b-a)/1e3:.0f}k boss {100*dmg[spec,w,'boss']/max(1,dmg[spec,w]):.0f}%" for w, (a, b) in enumerate(W)))
        for w, (a, b) in enumerate(W):
            if first.get(g, 1e9) >= b: tot[len(c) >= 2, spec, w].append((dmg[spec, w] / (b - a) / 1e3, dmg[spec, w, "boss"] / max(1, dmg[spec, w])))
print("\nmedian over pulls the member lived through the window: carried two or more / fewer")
for spec in ("Arms", "Feral", "Outlaw", "Resto", "Brew"):
    print(f"  {spec:7s}" + " | ".join("[%d..%d] " % W[w] + " / ".join("%s" % (f"{sorted(x[0] for x in v)[len(v)//2]:.0f}k boss {100*sorted(x[1] for x in v)[len(v)//2]:.0f}% n{len(v)}" if (v := tot[c, spec, w]) else "-") for c in (True, False)) for w in range(3)))
