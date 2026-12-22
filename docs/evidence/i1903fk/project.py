#!/usr/bin/env python3
"""The Hoardmonger at +24 with carried creatures against our party, projected: how long the pack lives and the boss fight lasts under our damage (the boss struck, or the
carried creatures struck first in the guide's order), and how often the tank dies before the pack does. Hits: the +24 reference's landed hits (before Stagger) drawn per creature
and second; the boss's spells at their own seconds. Tank: a share of each hit at once, a share over the next 10 s, own heals after damage taken, the
healer by missing health (`healrate.py`). Usage: project.py REF.json [N=2000] [SEED]"""
import collections, json, random, sys
from load import kind, tank_of
HP = dict(yearling=6.5e6, tender=24.4e6, gatherer=27.2e6, matriarch=31.2e6, boss=198.1e6)
ORDER = ["yearling", "tender", "gatherer", "matriarch"]            # the guide's carry_kill, then the rest
SETS = collections.OrderedDict([("boss alone", {}), ("two Yearlings (i1903dj)", dict(yearling=2)), ("14", dict(yearling=2, matriarch=1)), ("13", dict(tender=1, gatherer=2)), ("13+14", dict(yearling=2, tender=1, gatherer=2, matriarch=1)),
    ("13 (its +3)", dict(tender=2, gatherer=4)), ("13 (its +3)+14", dict(yearling=2, tender=2, gatherer=4, matriarch=1)), ("the +24 reference's pack", dict(yearling=2, tender=1, gatherer=4, matriarch=1))])
OWN = dict(old=.20, new=.256)      # own heals before overhealing, a share of the damage landed: `old` fitted to the recorded lows, `new` with i1903eq's replay (32.6 for 25.5)
HEALER = dict(ours=[26, 68, 88, 95, 105, 143, 140, 140], ref=[117, 139, 119, 183, 180, 180, 200, 200]); EDGE = [.1, .2, .3, .4, .5, .6, .8, 9]
def fight(pack, d1, a, f, first, head=0.0):
    """Lives of the carried creatures, the boss's kill time and the damage a second in the first 100 s. first: the carried creatures struck in ORDER."""
    c = [[q, HP[q] * (1 - head)] for q, n in pack.items() for _ in range(n)]; b = HP["boss"]; t = 0.0; end = {}; early = 0.0
    while b > 0 or any(x[1] > 0 for x in c):
        live = [i for i, x in enumerate(c) if x[1] > 0]; n = len(live) + (b > 0); d = d1 * n ** a * .5
        if t < 100: early += d
        tgt = min(live, key=lambda i: (ORDER.index(c[i][0]), c[i][1])) if first and live else None
        if tgt is None and b <= 0: tgt = live[0]
        for i in live: c[i][1] -= d * (1 - f) / n
        if b > 0: b -= d * (1 - f) / n
        if tgt is None: b -= d * f
        else: c[tgt][1] -= d * f
        t += .5
        for i in live:
            if c[i][1] <= 0: end[i] = t
        if b <= 0 and "boss" not in end: end["boss"] = t
    return [(x[0], end[i]) for i, x in enumerate(c)], end["boss"], early / 100
PASS = dict(old=[.12, .15, .15, .15, .17, .18, .18, .2, .22, .22, .23, .24, .24, .24, .29, .33, .48, .52, .15, .17], new=[.0, .15, .17, .17, .19, .2, .21, .22, .22, .23, .24, .25, .26, .27, .27, .28, .29, .29, .3, .3])
def tank(lives, bank, spells, pool, load, once, tick, own, healer, rng, until, wrath=0):
    """The second the tank dies (None: it lives) and its lowest health. wrath: seconds Mother's Wrath stays on the Matriarch after each Yearling's death."""
    cubs = sorted(e for q, e in lives if q == "yearling")
    hp = pool; due = collections.deque([0.0] * 10); mend = collections.deque([0.0] * 4); low = 1.0
    for s in range(int(until)):
        hit = sum(spells.get(s, ())) * load + (rng.choice(bank["boss"]) * load)
        for q, e in lives:
            if 5 <= s < e: hit += rng.choice(bank[q]) * load * (1 + .5 * sum(c <= s < c + wrath for c in cubs) if q == "matriarch" else 1)
        due.append(0.0); mend.append(0.0)
        for i in range(10): due[i] += hit * tick / 10
        for i in range(4): mend[i] += hit * own / 4
        hp -= hit * rng.choice(PASS[once]) + due.popleft()
        if hp <= 0: return s, 0.0
        miss = 1 - hp / pool; low = min(low, hp / pool)
        hp = min(pool, hp + mend.popleft() + 1e3 * healer[next(i for i, e in enumerate(EDGE) if miss < e)])
    return None, low
def main():
    k = next(k for k in json.load(open(sys.argv[1])) if k["level"] == 24); t = tank_of(k); N = int(sys.argv[2]) if len(sys.argv) > 2 else 2000; rng = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
    life = {}
    for e in k["ev"]["DamageDoneF"]:
        q = kind(k, e.get("targetID"))
        if q: life.setdefault((q, e.get("targetInstance", 0)), [e["t"], e["t"]])[1] = e["t"]
    sec = collections.defaultdict(float); spells = collections.defaultdict(list)
    for e in k["ev"]["DamageTakenF"]:
        q = kind(k, e.get("sourceID"))
        if not q or str(e["targetID"]) != t or e["type"] != "damage" or e["abilityGameID"] == 124255: continue
        v = e.get("amount", 0) + e.get("absorbed", 0)
        if q == "boss" and e["abilityGameID"] != 1: spells[int(e["t"])].append(v)
        else: sec[q, e.get("sourceInstance", 0), int(e["t"])] += v
    bank = {}
    for q in HP:
        bank[q] = [sec.get((q, i, s), 0.0) for (x, i), (a, b) in life.items() if x == q for s in range(5 if q != "boss" else 0, int(b if q != "boss" else 100))] or [0.0]
    bank["yearling"] = [37.5e3]      # the gather's rate (`bot_gather_incoming`): in the fight the reference's two live 3 s beside the tank
    print("landed a creature-second:", {q: f"{sum(v)/len(v)/1e3:.0f}k" for q, v in bank.items()})
    print("\n1. model check, 55 s: the tank dead / the median lowest health of the living and dead; recorded beside it")
    for name, pack, pool, cub, rec in (("boss alone, i1903dj", {}, 1.60e6, 0, "0 of 15 / 52%"), ("two Yearlings, i1903dj", dict(yearling=2), 1.66e6, 45, "0 of 12 / 55%"),
                                  ("two Yearlings and the Matriarch with Mother's Wrath kept, i1903dd", dict(yearling=2, matriarch=1), 1.46e6, 35, "6 of 11 / 36%"), ("the same with the Wrath removed in 3 s", dict(yearling=2, matriarch=1), 1.46e6, 35, "not recorded")):
        lives = [(q, cub if q == "yearling" else 99) for q, n in pack.items() for _ in range(n)]
        r = [tank(lives, bank, spells, pool, 1.0 if "dj" in name else 1.05, "old", .16, OWN["old"], HEALER["ours"], rng, 55, 3 if "removed" in name else 60) for _ in range(N)]
        print(f"   {name}: {100*sum(x[0] is not None for x in r)/N:.0f}% / {100*sorted(x[1] for x in r)[N//2]:.0f}%   recorded {rec}")
    print("\n2. our party, 0.97M/s on one creature, damage n^a, a quarter of it on the struck creature; seconds the pack lives, the boss lives; tank dead before the pack and before 100 s")
    print("   'merged': 1.70M health, hits at 1.0; healer ours / the reference's by missing health / ours with Mother's Wrath left on the Matriarch 60 s")
    for a in (.4, .5):
        for name, pack in SETS.items():
            row = []
            for first in (False, True) if pack else (False,):
                lives, boss, early = fight(pack, .97e6, a, .25, first); pe = max([e for _, e in lives] or [0]); o = {}
                for h, w in (("ours", 3), ("ref", 3), ("kept", 60)):
                    r = [tank(lives, bank, spells, 1.70e6, 1.0, "new", .18, OWN["new"], HEALER[h if h in HEALER else "ours"], rng, 100, w) for _ in range(N)]
                    o[h] = (100 * sum(x[0] is not None for x in r) / N, 100 * sum(x[0] is not None and x[0] < pe for x in r) / N)
                st = " ".join(f"{q[:5]}{e:.0f}" for q, e in lives)
                row.append(f"{'carried struck first' if first else 'boss struck'}: pack {pe:.0f} s, boss {boss:.0f} s, {early/1e6:.2f}M/s, tank dead by 100 s {o['ours'][0]:.0f}% / {o['ref'][0]:.0f}% / {o['kept'][0]:.0f}% [{st}]")
            print(f"   a={a} {name:26s} " + "\n" .join(row).replace("\n", "\n" + " " * 36))
    print("\n3. by key level, a = 0.5, the boss struck: hits and health 10% a level; tank dead by 100 s, healer ours / the reference's")
    for name, pack in SETS.items():
        out = []
        for lvl in range(14, 25):
            m = 1.1 ** (lvl - 24); lives, boss, _ = fight(pack, .97e6 / m, .5, .25, False)
            o = [100 * sum(tank(lives, bank, spells, 1.70e6, m, "new", .18, OWN["new"], HEALER[h if h in HEALER else "ours"], rng, 100, w)[0] is not None for _ in range(N // 2)) / (N // 2) for h, w in (("ours", 3), ("ref", 3), ("ours", 60))]
            out.append(f"+{lvl} {o[0]:.0f}/{o[1]:.0f}/{o[2]:.0f}")
        print(f"   {name:26s} " + "  ".join(out))
if __name__ == "__main__": main()
