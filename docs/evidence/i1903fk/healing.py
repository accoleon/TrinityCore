#!/usr/bin/env python3
"""project.py's tank with the healing terms of i1903fi's BotGatherProjection.h (7a83c587669): the party's healing 245k a second at most, less the need of the other members, given by
missing health; the tank's own healing 9.5% of the party's damage. First the recorded pulls, then the carried packs. Usage: healing.py REF.json [N=1000]"""
import collections, json, random, sys
import project as P
from load import kind, tank_of
OTHERS = 0.0      # what the other members need of the 245k: 0 (their own healing answers the boss) and 100k
def table(top): return [v * top / 143 for v in P.HEALER["ours"][:6]] + [top, top]
def tank(lives, bank, spells, pool, load, once, tick, own, healer, rng, until, wrath, d1):
    """project.tank with own healing `own` = ('hit', share) or ('dealt', share of the party's damage, d1 * n^0.5)."""
    cubs = sorted(e for q, e in lives if q == "yearling"); hp = pool; due = collections.deque([0.0] * 10); mend = collections.deque([0.0] * 4)
    for s in range(int(until)):
        hit = sum(spells.get(s, ())) * load + rng.choice(bank["boss"]) * load; n = 1 + sum(s < e for _, e in lives)
        for q, e in lives:
            if 5 <= s < e: hit += rng.choice(bank[q]) * load * (1 + .5 * sum(c <= s < c + wrath for c in cubs) if q == "matriarch" else 1)
        due.append(0.0); mend.append(0.0)
        for i in range(10): due[i] += hit * tick / 10
        for i in range(4): mend[i] += hit * own[1] / 4
        hp -= hit * rng.choice(P.PASS[once]) + due.popleft()
        if hp <= 0: return s
        miss = 1 - hp / pool; self_ = mend.popleft()
        if own[0] == "dealt": self_ = own[1] * d1 * n ** .5
        hp = min(pool, hp + self_ + 1e3 * healer[next(i for i, e in enumerate(P.EDGE) if miss < e)])
    return None
k = next(k for k in json.load(open(sys.argv[1])) if k["level"] == 24); t = tank_of(k); N = int(sys.argv[2]) if len(sys.argv) > 2 else 1000; rng = random.Random(1)
life, sec, spells = {}, collections.defaultdict(float), collections.defaultdict(list)
for e in k["ev"]["DamageDoneF"]:
    if q := kind(k, e.get("targetID")): life.setdefault((q, e.get("targetInstance", 0)), [e["t"], e["t"]])[1] = e["t"]
for e in k["ev"]["DamageTakenF"]:
    q = kind(k, e.get("sourceID"))
    if not q or str(e["targetID"]) != t or e["type"] != "damage" or e["abilityGameID"] == 124255: continue
    v = e.get("amount", 0) + e.get("absorbed", 0)
    if q == "boss" and e["abilityGameID"] != 1: spells[int(e["t"])].append(v)
    else: sec[q, e.get("sourceInstance", 0), int(e["t"])] += v
bank = {q: [sec.get((q, i, s), 0.0) for (x, i), (a, b) in life.items() if x == q for s in range(5 if q != "boss" else 0, int(b if q != "boss" else 100))] or [0.0] for q in P.HP}
bank["yearling"] = [37.5e3]
MODELS = [("mine (healer 143k, own by hits)", P.HEALER["ours"], None), ("204k", table(204), None), ("245k", table(245), None), ("245k less 100k for the others", table(145), ("dealt", .095)),
          ("245k, own 9.5% of damage", table(245), ("dealt", .095))]
print("recorded pulls, 55 s, tank dead %: boss alone 0 of 15 | two Yearlings 0 of 12 | with the Matriarch, Mother's Wrath kept 6 of 11 = 55%")
for name, heal, own in MODELS:
    out = []
    for pack, pool, cub, load in (({}, 1.60e6, 0, 1.0), (dict(yearling=2), 1.66e6, 45, 1.0), (dict(yearling=2, matriarch=1), 1.46e6, 35, 1.05)):
        lives = [(q, cub if q == "yearling" else 99) for q, n in pack.items() for _ in range(n)]
        out.append(100 * sum(tank(lives, bank, spells, pool, load, "old", .16, own or ("hit", P.OWN["old"]), heal, rng, 55, 60, .8e6) is not None for _ in range(N)) / N)
    print(f"  {name:34s}" + " | ".join(f"{x:.0f}" for x in out))
print("\ntank dead by 100 s, %, the boss struck; Mother's Wrath removed in 3 s / kept")
for lvl in (22, 23, 24):
    m = 1.1 ** (lvl - 24)
    for set_ in ("14", "13+14", "13 (its +3)", "13 (its +3)+14", "the +24 reference's pack"):
        lives, boss, _ = P.fight(P.SETS[set_], .97e6 / m, .5, .25, False); out = []
        for name, heal, own in MODELS:
            r = [100 * sum(tank(lives, bank, spells, 1.70e6, m, "new", .18, own or ("hit", P.OWN["new"]), heal, rng, 100, w, .97e6) is not None for _ in range(N)) / N for w in (3, 60)]
            out.append(f"{r[0]:.0f}/{r[1]:.0f}")
        print(f"  +{lvl} {set_:26s}" + " | ".join(out))
