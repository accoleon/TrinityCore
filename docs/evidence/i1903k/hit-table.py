#!/usr/bin/env python3
"""Per-spell damage taken per hit: a bots-events run against the Warcraft Logs reference, converted to the run's key level.

ours  = (damage + absorbed - staggered) / hits    our absorbed holds the Brewmaster's staggered part (staggered <= absorbed
        on every row); Warcraft Logs books that part under Stagger 124255, not under the hit, so it is taken out   over feature='damage' type='taken' rows (outcome not a full avoid)
ref   = (amount + absorbed) / hits               from the reference json damage_taken.by_spell
ref@N = ref / (GetLevelMultiplier(ref_level) / GetLevelMultiplier(N)) / affix   (Tyrannical 1.15 on bosses and their
        minions, Fortified 1.20 on the rest: the reference key carries both)
usage: hit-table.py EVENTS.sqlite RUN_ID [--ref JSON] [--level 2] [--spells a,b,...]
"""
import argparse, json, sqlite3, statistics, collections

def mult(level):
    return 1.07 ** max(min(level, 10) - 1, 0) * 1.10 ** max(level - 10, 0)

BOSS_SOURCES = {"The Hoardmonger", "Sentinel of Winter", "Nalorakk", "Echo of Nalorakk", "Spirit of Hunger"}

ap = argparse.ArgumentParser()
ap.add_argument("db"); ap.add_argument("run_id", type=int)
ap.add_argument("--ref", default="docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json")
ap.add_argument("--level", type=int, default=2)
ap.add_argument("--spells", default="")
a = ap.parse_args()
ref = json.load(open(a.ref))
lvl_ratio = mult(ref["keystone"]) / mult(a.level)
con = sqlite3.connect(a.db)
ours = collections.defaultdict(list); src = {}; unmit = collections.defaultdict(list)
for (p,) in con.execute("select payload from event where run_id=? and feature='damage' and type='taken'", (a.run_id,)):
    d = json.loads(p)
    if d.get("outcome") in ("miss", "dodge", "parry", "immune", "evade", "deflect", "resist") or (d.get("damage", 0) + d.get("absorbed", 0) - d.get("staggered", 0)) <= 0:
        continue
    sp = d.get("spell", 0) or 1
    v = d.get("damage", 0) + d.get("absorbed", 0) - d.get("staggered", 0)
    ours[sp].append(v); src[sp] = d.get("source", "")
    unmit[sp].append(d.get("original", 0))
want = [int(s) for s in a.spells.split(",") if s] or sorted(set(int(k) for k in ref["damage_taken"]["by_spell"]) | set(ours), key=lambda s: -ref["damage_taken"]["by_spell"].get(str(s), {"amount": 0})["amount"])
print(f"run {a.run_id}  ref +{ref['keystone']} -> +{a.level}: level ratio {lvl_ratio:.2f}")
print(f"{'spell':>8} {'name':26} {'ref hits':>8} {'ref@+'+str(a.level):>10} {'our hits':>8} {'ours':>9} {'ratio':>6}  source")
for s in want:
    r = ref["damage_taken"]["by_spell"].get(str(s))
    rp = None
    name = (r or {}).get("name") or ref["ability_names"].get(str(s), "")
    source = (r or {}).get("source", "") or src.get(s, "")
    if r and r["hits"]:
        aff = 1.15 if any(b in r["source"] for b in BOSS_SOURCES) else 1.20
        rp = (r["amount"] + r["absorbed"]) / r["hits"] / lvl_ratio / aff
    o = ours.get(s, [])
    om = statistics.mean(o) if o else None
    ratio = f"{om / rp:6.2f}" if (om and rp) else "     -"
    print(f"{s:>8} {name[:26]:26} {(r or {}).get('hits', 0):>8} {rp or 0:>10.0f} {len(o):>8} {om or 0:>9.0f} {ratio}  {source[:50]}")
