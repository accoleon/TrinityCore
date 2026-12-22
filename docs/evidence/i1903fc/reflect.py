#!/usr/bin/env python3
"""Spell Reflection 23920 around Spoiled Supplies: retail hits a channel with and without it.  usage: reflect.py kills.json"""
import collections, json, sys
n = collections.Counter()
for k in json.load(open(sys.argv[1])):
    for s in [e["t"] for e in k["ecasts"] if e["abilityGameID"] == 1234233 and e["type"] == "cast" and e["t"] < k["dur"] - 7]:
        hits = sum(1 for e in k["taken"] if e["abilityGameID"] == 1234734 and s < e["t"] < s + 9 and str(e["targetID"]) in k["players"])
        r = any(e["abilityGameID"] == 23920 and s - 5 < e["t"] < s + 6 for e in k["pcasts"])
        n["with Spell Reflection" if r else "without", hits] += 1
print("retail channels (use, hits on players):", dict(sorted(n.items())))
