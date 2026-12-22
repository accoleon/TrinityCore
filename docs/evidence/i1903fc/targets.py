#!/usr/bin/env python3
"""Whom Spoiled Supplies hits: hits a member takes in one channel in the logged kills, against three different members of five a wave drawn
independently, and how often a member of one wave is hit again in the next.  usage: targets.py kills.json [DB:RUNS for ours, pulls with five alive]"""
import collections, json, math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
def show(name, channels):
    n = collections.Counter(); rep = collections.Counter(); role = collections.Counter(); prev = collections.Counter()
    for ch in channels:                                     # {member: [wave numbers]}, five members
        for m, w in ch.items():
            n[len(w)] += 1; role[m[1]] += len(w); prev[m[1]] += 3
            for a, b in ((0, 1), (1, 2)):
                if a in w: rep["hit then hit" if b in w else "hit then not"] += 1
                else: rep["not then hit" if b in w else "not then not"] += 1
    t = sum(n.values()); e = {k: math.comb(3, k) * .6 ** k * .4 ** (3 - k) for k in range(4)}
    print(f"{name}: {len(channels)} channels; share of members hit k times", {k: f"{n[k] / t:.0%} (independent {e[k]:.0%})" for k in range(4)}, dict(rep), "hit share of waves by role", {r: f"{role[r] / prev[r]:.0%}" for r in role})
    print("   channels with a non-tank hit three times:", sum(any(len(w) == 3 and m[1] != "tank" for m, w in ch.items()) for ch in channels))
tank = ("Brewmaster", "Guardian", "Blood", "Vengeance", "Protection"); heal = ("Restoration", "Holy", "Mistweaver", "Discipline", "Preservation")
def role(s): return "tank" if s in tank else "healer" if s in heal else "damage"
high, all_ = [], []
for k in json.load(open(sys.argv[1])):
    ids = {i: s.split("-")[-1] for i, s in k["players"].items()}
    for s in [e["t"] for e in k["ecasts"] if e["abilityGameID"] == 1234233 and e["type"] == "cast" and e["t"] < k["dur"] - 7]:
        if any(e["abilityGameID"] == 23920 and s - 5 < e["t"] < s + 6 for e in k["pcasts"]): continue
        ch = {(i, role(x)): [] for i, x in ids.items()}
        for e in k["taken"]:
            if e["abilityGameID"] == 1234734 and s < e["t"] < s + 9 and str(e["targetID"]) in ids:
                i = str(e["targetID"]); ch[i, role(ids[i])].append(min(2, int((e["t"] - s - .9) / 2.2)))
        if len(ch) == 5: all_.append(ch); high += [ch] if k["level"] >= 21 else []
show("retail +14 to +25, channels without Spell Reflection", all_)
if high: show("  of them +21 and more", high)
if len(sys.argv) > 2:
    import hoardlib as h
    con, runs = h.connect(sys.argv[2]); ours = []
    for p in h.pulls(con, runs):
        hits = [((t - p["start"]) / 1000, g) for g in p["members"] for t, *_, d in h.rows(con, g, p["start"], p["end"], ["Combat.damage.taken"]) if d["spell"] == 1234734]
        dead = min([a for a, _, _ in p["deaths"]] or [1e9]); first = min([t for t, _ in hits] or [1e9])
        if first + 5.5 > dead: continue
        ch = {(g, {"Brew": "tank", "Resto": "healer"}.get(s, "damage")): sorted({min(2, int((t - first + .4) / 2.2)) for t, x in hits if x == g and t < first + 6.5}) for g, s in p["members"].items()}
        ours.append(ch)
    show("ours, first channel with five alive", ours)
