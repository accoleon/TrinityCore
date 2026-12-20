#!/usr/bin/env python3
"""Big area and burst casts around the stand: when each is cast relative to the stand and how many distinct creatures
the player damages in the 3 s after it. Reference from the cache; ours from ours_extract.py output.
Usage: aoe_timing.py OURS.json OUT.txt"""
import json, os, statistics, sys
from collections import defaultdict
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903-survival24"))
import wcl

KEY = {"Brewmaster": {121253: "Keg Smash", 115181: "Breath of Fire", 132578: "Invoke Niuzao"},
       "Arms": {446035: "Bladestorm", 227847: "Bladestorm", 845: "Cleave", 107574: "Avatar", 167105: "Colossus Smash", 260708: "Sweeping Strikes"},
       "Outlaw": {13877: "Blade Flurry", 51690: "Killing Spree", 271877: "Blade Rush", 13750: "Adrenaline Rush"},
       "Feral": {285381: "Primal Wrath", 1243807: "Frantic Frenzy", 106785: "Swipe", 102543: "Incarnation", 5217: "Tiger's Fury"},
       "Restoration": {1064: "Chain Heal"}}
WIN = {"w1": (10, 16, 31, 61), "w2": (100, 107, 122, 152)}
actors, ab = wcl.master()
owner = {a["id"]: a["petOwner"] for a in actors.values() if a.get("petOwner") in wcl.PLAYERS}
out = open(sys.argv[2], "w")
ours = json.load(open(sys.argv[1]))
for w, (lo, beg, st, hi) in WIN.items():
    print(f"=== {w}: (time from the stand s / creatures damaged by the player in the next 3 s)", file=out)
    win = (wcl.FIGHT_START + lo * 1000, wcl.FIGHT_START + hi * 1000)
    dd, _ = wcl.events("DamageDone", "Friendlies", win)
    ce, _ = wcl.events("Casts", "Friendlies", win)
    hits = defaultdict(list)
    for e in dd:
        if e["type"] != "damage" or e.get("targetID") in wcl.PLAYERS or e.get("targetID") in owner:
            continue
        own = e["sourceID"] if e["sourceID"] in wcl.PLAYERS else owner.get(e["sourceID"])
        if own:
            hits[wcl.PLAYERS[own]].append((wcl.fight_s(e["timestamp"]), f'{e["targetID"]}.{e.get("targetInstance", 0)}'))
    for spec, keys in KEY.items():
        for sid, n in keys.items():
            rt = [wcl.fight_s(e["timestamp"]) for e in ce if e["type"] == "cast" and wcl.PLAYERS.get(e["sourceID"]) == spec
                  and e["abilityGameID"] == sid]
            rr = [f"{t - st:+.0f}/{len({k for (x, k) in hits[spec] if t <= x < t + 3})}" for t in rt]
            orows = []
            PER = {}
            for p in ours:
                a = p["anchors"]
                b, s = (a["begin12"], a["stand12"]) if w == "w1" else (a["begin21"], a["stand21"])
                if b is None or s is None:
                    continue
                end = min([x for x in p.get("wipes", []) if x > b] + [s + 30])
                P = p["players"][spec]
                for t, sp, src in P["casts"]:
                    if sp == sid and b - 6 <= t < end:
                        orows.append((t - s, len({d[4] for d in P["damage"] if t <= d[0] < t + 3})))
                        if t >= s:
                            PER.setdefault(p["suffix"], []).append((t - s, 0))
            if not rt and not orows:
                continue
            gather = [x for x in orows if x[0] < 0]
            stack = [x for x in orows if x[0] >= 0]
            fmt = lambda v: f"{len(v)} casts, median {statistics.median([y for _, y in v]):.0f} creatures" if v else "0 casts"
            print(f"{spec:12} {n:18} ref: {' '.join(rr) or '-'}", file=out)
            print(f"{'':12} {'':18} ours pooled: before the stand {fmt(gather)}; after {fmt(stack)}; "
                  f"first cast after the stand per party median {statistics.median(FIRST) if (FIRST := [min(x[0] for x in v) for v in PER.values() if v]) else float("nan"):+.1f} s", file=out)
out.close()
