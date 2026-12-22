#!/usr/bin/env python3
"""Spoiled Supplies 1234233 in retail: hits of 1234734 after each cast, per wave and per member. usage: ref_supplies.py kills.json [-v]"""
import collections, json, statistics as st, sys
kills = json.load(open(sys.argv[1])); verbose = "-v" in sys.argv
total = collections.Counter(); most = collections.Counter(); offs = collections.Counter(); wave = collections.Counter(); share = collections.Counter(); dup = 0; waves_n = 0
casts_seen = collections.Counter(); ab = collections.Counter()
for k in kills:
    casts = [e for e in k["ecasts"] if e["abilityGameID"] == 1234233 and e["type"] == "cast"]
    throws = [e for e in k["ecasts"] if e["abilityGameID"] == 1234734]
    casts_seen[len(throws)] += 1
    hits = [e for e in k["taken"] if e["abilityGameID"] == 1234734]
    deaths = {}
    for c in casts:
        rs = [h for h in hits if 0 < h["t"] - c["t"] < 12 and h["type"] == "damage"]
        if c["t"] + 10 > k["dur"] or not rs: continue
        total[len(rs)] += 1
        n = collections.Counter(h["targetID"] for h in rs)
        most[max(n.values())] += 1
        for h in rs: offs[round((h["t"] - c["t"]) * 5) / 5] += 1; ab[h.get("hitType")] += 1
        gr = []
        for h in rs:
            if gr and h["t"] - gr[-1][0]["t"] < 1.35: gr[-1].append(h)
            else: gr.append([h])
        wave[tuple(len(g) for g in gr)] += 1
        for g in gr:
            waves_n += 1
            if len({h["targetID"] for h in g}) < len(g): dup += 1
        for t, v in n.items(): share[(k["players"].get(str(t)), )] += v
        if verbose: print(k["run"], k["level"], round(c["t"], 1), [[(round(h["t"] - c["t"], 2), k["players"][str(h["targetID"])].split("-")[1][:5]) for h in g] for g in gr])
print("throw cast events per kill", casts_seen, "hit types", ab)
print("hits a channel", sorted(total.items()), "most on one member", sorted(most.items()))
print("wave sizes", wave.most_common(12), "waves", waves_n, "with one member twice", dup)
print("offsets", sorted(offs.items()))
