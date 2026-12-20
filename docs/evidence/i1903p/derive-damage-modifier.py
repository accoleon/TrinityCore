#!/usr/bin/env python3
"""DamageModifier per Den of Nalorakk creature = reference unmitigated melee swing at +N / our raw swing at DamageModifier 1.

ours raw  = median(original + clean) of the creature's normal auto-attack swings on bots (damage 'taken' events with no spell)
            from a run on DamageModifier 1 (original = after armor, clean = the armor part).
ref raw   = median unmitigatedAmount of ability 1 at the reference keystone, converted to +N:
            / (level multiplier(ref key) / level multiplier(N)) / (1.15 boss damage Tyrannical | 1.20 trash damage Fortified)
Entries without own events in either side take the median ratio of their family (boss / trash).
Also prints the swing interval (mode of same-source same-target gaps, 0.1 s bins) of both sides to compare BaseAttackTime.
usage: derive-damage-modifier.py EVENTS.sqlite RUN_ID [--ref-events JSON] [--level 2] [--sql OUT.sql]
"""
import argparse, json, sqlite3, statistics as st, collections, os
HERE = os.path.dirname(os.path.abspath(__file__))
BOSS = {"The Hoardmonger", "Sentinel of Winter", "Nalorakk", "Echo of Nalorakk", "Spirit of Hunger", "Avatar of Determination"}
# melee creatures of the dungeon: entry -> (name, family); the combat entries of map 2825 without own events take the family ratio
ENTRIES = {241808: ("Territorial Matriarch", "t"), 241809: ("Curious Yearling", "t"), 241812: ("The Hoardmonger", "b"),
    241813: ("Thornclaw Gatherer", "t"), 241814: ("Earthwhisper Tender", "t"), 241816: ("Keen-Eyed Striker", "t"),
    245752: ("Keen-Eyed Striker", "t"), 241869: ("Avatar of Determination", "b"), 241872: ("Frigid Mauler", "t"),
    241874: ("Frostfang", "t"), 241876: ("Glacial Revenant", "t"), 241911: ("Terra Rumbler", "t"), 244100: ("Sentinel of Winter", "b"),
    244889: ("Loa Speaker Nanea", "t"), 245139: ("Stormbound Mystic", "t"), 245143: ("Ruthless Totemcaller", "t"),
    245145: ("Bonded Beasttamer", "t"), 245146: ("Grizzled Warbringer", "t"), 245190: ("Loyal Saberfang", "t"),
    245855: ("Spirit of Hunger", "b"), 246404: ("Nalorakk", "b")}
# BaseAttackTime (ms) where the reference's swing interval on one target (same-source same-target gaps, a clean run of
# equal steps) differs from our 2000 (BaseAttackTime 0 = 2000): Avatar of Determination / Sentinel of Winter swing every 4.0 s
# (686,696,700,705,709,713 ...), The Hoardmonger every 1.0 s (283.6,284.6,285.6,286.6,287.6). The weapon swing scales with
# BaseAttackTime (GetAPMultiplier), so the DamageModifier is the ratio at 2000 times 2000 / BaseAttackTime.
ATTACK = {241869: 4000, 244100: 4000, 241812: 1000}
def mult(l): return 1.07 ** max(min(l, 10) - 1, 0) * 1.10 ** max(l - 10, 0)
def mode_gap(ts):
    g = [round(b - a, 1) for a, b in zip(sorted(ts), sorted(ts)[1:]) if 0.3 < b - a < 12]
    return collections.Counter(g).most_common(1)[0][0] if g else None
ap = argparse.ArgumentParser(); ap.add_argument("db"); ap.add_argument("run_id", type=int)
ap.add_argument("--ref-events", default=os.path.join(HERE, "ref-damage-taken-events.json")); ap.add_argument("--level", type=int, default=2)
ap.add_argument("--sql"); a = ap.parse_args()
rev = json.load(open(a.ref_events)); L = mult(rev["keystone"]) / mult(a.level)
R = collections.defaultdict(list); RG = collections.defaultdict(lambda: collections.defaultdict(list))
for t, sp, s, tg, am, ab, um in rev["events"]:
    if sp == 1 and um:
        R[s].append(um / L / (1.15 if s in BOSS else 1.20)); RG[s][tg].append(t)
con = sqlite3.connect(a.db)
O = collections.defaultdict(list); OG = collections.defaultdict(lambda: collections.defaultdict(list)); OE = collections.defaultdict(set)
for g, t, p in con.execute("select guid,t,payload from event where run_id=? and feature='damage' and type='taken'", (a.run_id,)):
    d = json.loads(p)
    if d.get("spell") or d.get("outcome") != "normal" or d.get("clean") is None or d["original"] + d["clean"] <= 0:
        continue
    O[d["source"]].append(d["original"] + d["clean"]); OG[d["source"]][(d["source_guid"], g)].append(t / 1000); OE[d["source"]].add(d.get("source_entry"))
ratio = {}; rows = []
for name in sorted(set(O) & set(R)):
    o = st.median(O[name]); r = st.median(R[name]); ratio[name] = r / o
    rg = [mode_gap(v) for v in RG[name].values() if len(v) > 3]; og = [mode_gap(v) for v in OG[name].values() if len(v) > 3]
    rg = [x for x in rg if x]; og = [x for x in og if x]
    rows.append((name, len(O[name]), o, len(R[name]), r, r / o, st.median(rg) if rg else None, st.median(og) if og else None))
print(f"run {a.run_id}  ref +{rev['keystone']} -> +{a.level}: level ratio {L:.2f}")
print(f"{'creature':24} {'n_o':>4} {'ours raw':>9} {'n_r':>4} {'ref raw':>9} {'DamageMod':>9} {'ref gap':>7} {'our gap':>7}")
for n, no, o, nr, r, q, rg, og in rows:
    print(f"{n:24} {no:4} {o:9.0f} {nr:4} {r:9.0f} {q:9.2f} {rg or 0:7.1f} {og or 0:7.1f}")
fam = {f: st.median([ratio[n] for n in ratio if (n in BOSS) == (f == "b") and n != "The Hoardmonger"]) for f in "tb"}
print(f"family median: trash {fam['t']:.2f}  boss {fam['b']:.2f}")
out = []
print(f"\n{'entry':>7} {'creature':24} {'DamageModifier':>14}  source")
for e, (n, f) in sorted(ENTRIES.items()):
    own = n in ratio and (len(R[n]) >= 5 and len(O[n]) >= 5)
    q = ratio[n] if own else fam[f]
    q = q * 2000 / ATTACK.get(e, 2000)
    out.append((e, n, round(q, 2), "own" if own else "family"))
    print(f"{e:7} {n:24} {q:14.2f}  {'own' if own else 'family ' + f}")
if a.sql:
    with open(a.sql, "w") as fh:
        fh.write(f"-- DamageModifier = reference unmitigated melee swing at +{a.level} / our raw swing at DamageModifier 1 (derive-damage-modifier.py,\n-- docs/evidence/i1903p; reference report {rev['report']} +{rev['keystone']}, level multiplier ratio {L:.2f}, Fortified 1.20 trash / Tyrannical 1.15 boss).\n")
        fh.write("-- entry | creature | DamageModifier | source\n" + "".join(f"-- {e} | {n} | {q} | {s}\n" for e, n, q, s in out))
        fh.write("-- Rows exist only for DifficultyID 0 (Normal/Heroic/Mythic and the keystone fall back to it), so the value is set there.\n")
        for e, at in sorted(ATTACK.items()):
            fh.write(f"UPDATE `creature_template` SET `BaseAttackTime`={at} WHERE `entry`={e};\n")
        for e, n, q, s in out:
            fh.write(f"UPDATE `creature_template_difficulty` SET `DamageModifier`={q} WHERE `Entry`={e} AND `DifficultyID`=0;\n")
