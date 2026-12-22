#!/usr/bin/env python3
"""Whom each member strikes while the boss and carried creatures live: per reference, member and window, the targets its casts name (share per
kind) and its damage a second. Usage: dealers.py REF.json"""
import collections, json, sys
from load import kind, tank_of
W = [(-10, 0), (0, 10), (10, 40), (40, 70), (70, 100), (100, 160)]
def main():
    for k in sorted(json.load(open(sys.argv[1])), key=lambda k: k["level"]):
        P, T, pets = k["players"], tank_of(k), k["pets"]; life = {}
        dmg = collections.Counter(); cast = collections.defaultdict(collections.Counter); hits = collections.defaultdict(lambda: collections.defaultdict(set))
        win = lambda t: next((i for i, (a, b) in enumerate(W) if a <= t < b), None)
        for e in k["ev"]["DamageDoneF"]:
            q = kind(k, e.get("targetID")); me = str(e.get("sourceID")); me = me if me in P else str(pets.get(me)); w = win(e["t"])
            if e["type"] != "damage" or not q: continue
            life.setdefault((q, e.get("targetInstance", 0)), [e["t"], e["t"]])[1] = e["t"]
            if w is not None: dmg[me, w] += e.get("amount", 0) + e.get("absorbed", 0); dmg[me, w, q] += e.get("amount", 0) + e.get("absorbed", 0)
        for e in k["ev"]["CastsF"]:
            q = kind(k, e.get("targetID")); w = win(e["t"])
            if e["type"] == "cast" and q and w is not None and str(e["sourceID"]) in P and e.get("abilityGameID") != 1: cast[str(e["sourceID"]), w][q] += 1
        print(f"\n+{k['level']}  first and last hit: " + ", ".join(f"{q}{i} {a:.0f}..{b:.0f}" for (q, i), (a, b) in sorted(life.items(), key=lambda x: x[1][1])))
        for me, spec in sorted(P.items(), key=lambda x: (x[0] == T, x[1])):
            row = []
            for w, (a, b) in enumerate(W):
                n = sum(cast[me, w].values()); row.append(f"[{a}..{b}] {dmg[me,w]/(b-a)/1e3:.0f}k boss {100*dmg[me,w,'boss']/max(1,dmg[me,w]):.0f}% casts " + " ".join(f"{q[:5]}{100*c//n}" for q, c in cast[me, w].most_common()))
            print(f"  {'*' if me == T else ' '}{spec:20s} " + " | ".join(row))
if __name__ == "__main__": main()
