"""Retail raid finder: each sampled player's CombatantInfo (item level, primary stat, crit/haste/mastery/versatility
ratings, auras at pull) beside the mean hit and crit rate of a reference spell, for players of one spec on one encounter.
usage: python3 -I wcl_combatant.py <encounter id> <class> <spec> <reference spell id> [n] [--json out]"""
import sys, json, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
args = [a for a in sys.argv[1:] if not a.startswith("--")]
EID, cls, spec, REF = int(args[0]), args[1], args[2], int(args[3])
N = int(args[4]) if len(args) > 4 else 10
out = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
rows = []
for p in range(1, 4):
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "%s", specName: "%s", page: %d) } } }'
                 % (EID, cls, spec, p))["worldData"]["encounter"]["characterRankings"]
    rows += cr.get("rankings", [])
    if not cr.get("hasMorePages"): break
rows.sort(key=lambda r: r["amount"])
# the middle of the ranking, not its bottom: the median player
mid = len(rows) // 2
sample = rows[max(0, mid - N // 2): mid + (N - N // 2)]
res, aura_count = [], {}
for r in sample:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } abilities { gameID name } }'))["reportData"]["report"]["masterData"]
    abil = {a["gameID"]: a["name"] for a in pl["abilities"]}
    ids = [a["id"] for a in pl["actors"] if a["name"] == name]
    if not ids: continue
    sid = ids[0]
    ev = w.query(base % (code, 'events(fightIDs: [%d], dataType: CombatantInfo, startTime: %d, endTime: %d) { data }'
                         % (fid, f["startTime"], f["endTime"])))["reportData"]["report"]["events"]["data"]
    ci = next((e for e in ev if e.get("sourceID") == sid), None)
    if not ci: continue
    d = w.query(base % (code, 'table(fightIDs: [%d], dataType: DamageDone, sourceID: %d)' % (fid, sid)))["reportData"]["report"]["table"]["data"]
    ents = {}
    def walk(es):
        for e in es:
            if e.get("subentries"): walk(e["subentries"])
            else: ents[e["guid"]] = e
    walk(d["entries"])
    ref = ents.get(REF)
    if not ref: continue
    n = ref.get("hitCount", 0) + ref.get("tickCount", 0)
    crit = ref.get("critHitCount", 0) + ref.get("critTickCount", 0)
    mean = ref["total"] / n if n else 0
    # the shirt and tabard carry item level 1; the rest are the equipped slots
    gear = [g for g in ci.get("gear", []) if (g.get("itemLevel") or 0) > 100]
    ilvl = st.mean(g["itemLevel"] for g in gear) if gear else 0
    auras = sorted({(a.get("ability"), abil.get(a.get("ability"), "?")) for a in ci.get("auras", [])})
    for a in auras: aura_count[a] = aura_count.get(a, 0) + 1
    row = dict(name=name, report=f"{code}/{fid}", dps=r["amount"], ilvl=round(ilvl, 1), rank_ilvl=r.get("ilvl", r.get("itemLevel")),
               str=ci.get("strength"), agi=ci.get("agility"), int=ci.get("intellect"), sta=ci.get("stamina"),
               crit=ci.get("critSpell"), critMelee=ci.get("critMelee"), haste=ci.get("hasteSpell"), mastery=ci.get("mastery"),
               vers=ci.get("versatilityDamageDone"), mean_hit=round(mean), hits=n, crit_pct=round(100 * crit / n, 1) if n else 0,
               auras=[a[0] for a in auras])
    res.append(row)
    print(f"  {name:14s} {row['report']:22s} dps {row['dps']:7.0f} ilvl {row['ilvl']:5.1f} (ranking {row['rank_ilvl']}) str {row['str']} agi {row['agi']} int {row['int']} "
          f"crit {row['crit']}/{row['critMelee']} haste {row['haste']} mast {row['mastery']} vers {row['vers']} | ref mean {mean:.0f} n {n} crit% {row['crit_pct']}")
print(f"\n{cls}-{spec} encounter {EID}, {len(res)} players around the median; medians:")
for k in ("dps", "ilvl", "rank_ilvl", "str", "agi", "int", "crit", "critMelee", "haste", "mastery", "vers", "mean_hit", "crit_pct"):
    vals = [x[k] for x in res if x.get(k) is not None]
    if vals: print(f"  {k:9s} {st.median(vals):10.1f}")
print("\nauras at pull (players carrying it):")
for (aid, an), c in sorted(aura_count.items(), key=lambda kv: -kv[1]):
    print(f"  {c:2d}/{len(res)}  {aid:>8}  {an}")
if out: Path(out).write_text(json.dumps(res, indent=1))
