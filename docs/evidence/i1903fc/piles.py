#!/usr/bin/env python3
"""The Hoardmonger's piles. Retail: which pile at which boss health, the boss's position before the run and its distance to each pile
creature. Ours: the piles of each pull in order, read from the ability that changed (Server.log is not archived for these runs): the first
Bonespike Slam 1235129, Hearty Bellow 1235125 after each Resourceful Measures 1235072.
usage: piles.py kills.json [DB:RUNS]"""
import collections, json, math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
PILE = {"bone": (4266.4, -5266.6), "meat": (4267.3, -5214.1), "mushroom": (4212.3, -5235.7)}
SPELL = {1235075: "bone", 1235072: "meat", 1235076: "mushroom"}
order = collections.Counter(); nearest = collections.Counter()
for k in sorted(json.load(open(sys.argv[1])), key=lambda k: -k["level"]):
    boss = {i for i, g in k["npc"].items() if g == 241812}
    rows = sorted(r for key, v in k["pos"].items() if key.split(".")[0] in boss for r in v)
    used, line = [], []
    for e in k["ecasts"]:
        if e["type"] != "begincast" or e["abilityGameID"] not in SPELL: continue
        n = SPELL[e["abilityGameID"]]
        b = [r for r in rows if r[0] < e["t"] - 1.2][-1]; x, y = b[2], -b[1]   # Warcraft Logs' x is -y of the game
        d = {p: math.hypot(x - q[0], y - q[1]) for p, q in PILE.items() if p not in used}
        nearest[min(d, key=d.get) == n] += 1
        used.append(n); line.append(f"{n} at {100 * b[4] / b[5]:.0f}% from ({x:.0f}, {y:.0f}) " + "/".join(f"{p[:2]} {v:.0f}" for p, v in d.items()))
    order[k["level"] >= 21, tuple(used)] += 1
    print(f"+{k['level']} {k['run']}: " + "; ".join(line))
print("orders:", {("+21 or more" if a else "+14 to +20") + " " + ", ".join(o): c for (a, o), c in order.items()}, "| the pile was the nearest unused one:", dict(nearest))
if len(sys.argv) > 2:
    import hoardlib as h
    con, runs = h.connect(sys.argv[2]); marks = ",".join(map(str, runs)); inst = {}
    casts = [(r, t, json.loads(p)) for r, t, p in con.execute(f"select run_id, t, payload from event where type='enemy_cast' and run_id in ({marks}) and payload like '%\"caster_entry\":241812%' order by t")]
    seen = collections.Counter()
    for p in h.pulls(con, runs):
        i = con.execute("select instance_id from encounter where id=?", (p["id"],)).fetchone()[0]
        own = [(round((t - p["start"]) / 1000, 1), d["spell"]) for r, t, d in casts if r == p["run"] and d["instance_id"] == i and p["start"] - 500 <= t <= p["end"]]
        piles, got = [], set()
        for j, (t, s) in enumerate(own):
            if s != 1235072: continue
            later = {q for u, q in own if u > t}
            nxt = [q for u, q in own if u > t and q != 1235072 and q != 1234233]
            slam, bellow = next((q for q in nxt if q in (1234021, 1235129)), None), next((q for q in nxt if q in (1234681, 1235125)), None)
            n = "bone" if slam == 1235129 and "bone" not in got else "meat" if bellow == 1235125 and "meat" not in got else "pull ended" if not slam or not bellow else "mushroom"
            got.add(n); piles.append(f"{n} {t}")
        seen[", ".join(x.split(" ")[0] if x[0] != "p" else "pull ended" for x in piles)] += 1
        print("ours pull", p["id"], f"{(p['end'] - p['start']) / 1000:.0f} s, boss {p['boss_end']:.0f}%:", "; ".join(piles))
    print("our orders:", dict(seen))
