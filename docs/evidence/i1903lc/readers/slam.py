"""The tank at each Forceful Slam 1297797 (+24, earlier group): hit as % of maximum health, health before, own defensives running, deaths. usage: slam.py DB RUN LETTER"""
import sys, os, collections as C, statistics as S
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903kq/readers"))
from ours import load
IDS = {115203: "Fortifying Brew", 1241059: "Celestial Infusion", 119582: "Purifying Brew", 322101: "Expel Harm"}
a = sys.argv; n = 0; hits = []; before = []; dead = []; up = C.Counter(); casts = C.Counter(); secs = 0
for p in load(a[1], int(a[2]), "Nalorakk", ("Combat.damage", "Combat.death", "Combat.timeline", "Combat.rotation")):
    if not p["tag"].startswith(a[3]) or p["tag"][1] not in "abcdefgh": continue
    g = next((g for g in p["who"] if p["who"][g][2] == 268), None)
    if not g: continue
    ev = [e for e in p["ev"] if e[1] == g]; die = [e[0] for e in ev if e[2] == "Combat.death" and e[3] == "died"]; secs += min(die + [p["len"]])
    D = [(e[0], IDS[e[6].get("spell")]) for e in ev if e[2] == "Combat.rotation" and e[3] == "cast_verified" and e[6].get("spell") in IDS]
    for t, s in D: casts[s] += 1
    for t, _, k, ty, x, y, d in ev:
        if k == "Combat.damage" and ty == "taken" and d.get("spell") == 1297797:
            n += 1; hits.append(100 * d["damage"] / d["max_hp"]); before.append(100 * (d["hp"] + d["damage"]) / d["max_hp"])
            for s in {s for u, s in D if 0 <= t - u <= {"Fortifying Brew": 15}.get(s, 8)}: up[s] += 1
            if any(0 <= q - t < 1 for q in die): dead.append((p["tag"], round(t)))
print(f"Slams on the tank {n}: hit median {S.median(hits):.0f} %, highest {max(hits):.0f} %; running at it {dict(up)}; tank dead at it {len(dead)} {dead}")
print("casts a minute alive:", {s: round(60 * c / secs, 2) for s, c in casts.items()})
