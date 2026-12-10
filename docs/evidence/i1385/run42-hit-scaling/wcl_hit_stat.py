"""Retail raid finder: for players around the median of one spec on one encounter, the primary stat and versatility at
pull (CombatantInfo) beside each named spell's non-crit hits on the boss (mean, min, count) and crit rate. The ratio
non-crit mean / primary stat compares with a bot's at any stat level.
usage: python3 -I wcl_hit_stat.py <encounter id> <boss name> <class> <spec> <primary: strength|agility|intellect> <spell id,...> [n]"""
import sys, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, BOSS, cls, spec, PRIM = int(sys.argv[1]), sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5]
SPELLS = [int(x) for x in sys.argv[6].split(",")]
N = int(sys.argv[7]) if len(sys.argv) > 7 else 10
rows = []
for p in range(1, 4):
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "%s", specName: "%s", page: %d) } } }'
                 % (EID, cls, spec, p))["worldData"]["encounter"]["characterRankings"]
    rows += cr.get("rankings", [])
    if not cr.get("hasMorePages"): break
rows.sort(key=lambda r: r["amount"])
mid = len(rows) // 2
sample = rows[max(0, mid - N // 2): mid + (N - N // 2)]
base = '{ reportData { report(code: "%s") { %s } } }'
agg = {s: [] for s in SPELLS}
prims, verss = [], []
print(f"{cls}-{spec} encounter {EID} ({BOSS}): {len(sample)} players around the median of {len(rows)} ranked")
for r in sample:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } }'))["reportData"]["report"]["masterData"]["actors"]
    ids = [a["id"] for a in pl if a["name"] == name]
    if not ids: continue
    sid = ids[0]
    ev = w.query(base % (code, 'events(fightIDs: [%d], dataType: CombatantInfo, startTime: %d, endTime: %d) { data }'
                         % (fid, f["startTime"], f["endTime"])))["reportData"]["report"]["events"]["data"]
    ci = next((e for e in ev if e.get("sourceID") == sid), None)
    if not ci: continue
    prim, vers = ci.get(PRIM), ci.get("versatilityDamageDone")
    prims.append(prim); verss.append(vers)
    line = f"  {name:14s} {code}/{fid:<3} dps {r['amount']:7.0f} {PRIM[:3]} {prim} vers {vers} crit {ci.get('critMelee')} haste {ci.get('hasteMelee')} mast {ci.get('mastery')} |"
    for s in SPELLS:
        d = w.query(base % (code, 'table(fightIDs: [%d], dataType: DamageDone, sourceID: %d, abilityID: %d)' % (fid, sid, s)))["reportData"]["report"]["table"]["data"]
        e = next((x for x in d.get("entries", []) if x.get("name") == BOSS), None)
        if not e: line += f" {s}: -"; continue
        hit = next((h for h in e.get("hitdetails", []) if h["type"] in ("Hit", "Tick")), None)
        n = e.get("hitCount", 0) + e.get("tickCount", 0)
        cr_ = (e.get("critHitCount", 0) + e.get("critTickCount", 0)) / n if n else 0
        if not hit or not hit["count"]: line += f" {s}: no non-crit"; continue
        m = hit["total"] / hit["count"]
        agg[s].append(dict(mean=m, min=hit["min"], n=hit["count"], crit=cr_, prim=prim, vers=vers))
        line += f" {s}: nc mean {m:.0f} min {hit['min']} n {hit['count']} crit {100 * cr_:.0f}%"
    print(line)
print(f"\nmedians: {PRIM} {st.median(prims):.0f}, versatility rating {st.median(verss):.0f}")
for s in SPELLS:
    a = agg[s]
    if not a: print(f"  {s}: no data"); continue
    print(f"  {s}: non-crit mean {st.median(x['mean'] for x in a):.0f}, min {st.median(x['min'] for x in a):.0f}, crit {100 * st.median(x['crit'] for x in a):.0f}%, "
          f"non-crit mean / {PRIM[:3]} {st.median(x['mean'] / x['prim'] for x in a):.2f} (in {len(a)})")
