"""Retail raid finder: per-hit damage of each spell (pets included) relative to a reference spell, for the lowest-ranked
players of a spec on one encounter: total, hits, mean hit, mean hit / reference spell's mean hit, uptime% of the spell
where WCL reports one. The ratio is gear-independent, so it compares with a bot's ratio at any item level.
usage: python3 -I wcl_per_hit.py <encounter id> <class> <spec> <reference spell id> [n]"""
import sys, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, cls, spec, REF = int(sys.argv[1]), sys.argv[2], sys.argv[3], int(sys.argv[4])
N = int(sys.argv[5]) if len(sys.argv) > 5 else 10
rows = []
for p in range(1, 4):
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "%s", specName: "%s", page: %d) } } }'
                 % (EID, cls, spec, p))["worldData"]["encounter"]["characterRankings"]
    rows += cr.get("rankings", [])
    if not cr.get("hasMorePages"): break
rows.sort(key=lambda r: r["amount"])
ratio, hits_pm, names, uptime = {}, {}, {}, {}
for r in rows[:N]:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    dur = (f["endTime"] - f["startTime"]) / 1000
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } }'))["reportData"]["report"]["masterData"]["actors"]
    ids = [a["id"] for a in pl if a["name"] == name]
    if not ids: continue
    d = w.query(base % (code, 'table(fightIDs: [%d], dataType: DamageDone, sourceID: %d)' % (fid, ids[0])))["reportData"]["report"]["table"]["data"]
    ents = {}
    def walk(es):
        for e in es:
            if e.get("subentries"): walk(e["subentries"])
            else: ents[e["guid"]] = e
    walk(d["entries"])
    ref = ents.get(REF)
    if not ref or not ref.get("hitCount"): continue
    refm = ref["total"] / (ref["hitCount"] + ref.get("tickCount", 0))
    for g, e in ents.items():
        n = e.get("hitCount", 0) + e.get("tickCount", 0)
        if not n: continue
        names[g] = e["name"]
        ratio.setdefault(g, []).append(e["total"] / n / refm)
        hits_pm.setdefault(g, []).append(n / dur * 60)
        if e.get("uptime"): uptime.setdefault(g, []).append(100 * e["uptime"] / (dur * 1000))
    print(f"  {name:14s} {code}/{fid} dur {dur:.0f}s ref mean hit {refm:.0f}")
print(f"\n{cls}-{spec} encounter {EID}: mean hit / mean hit of {REF} (median over players), hits per minute, uptime%")
for g in sorted(ratio, key=lambda g: -st.median(ratio[g])):
    up = f"{st.median(uptime[g]):5.1f}" if g in uptime else "     "
    print(f"  {g!s:>8} {names[g][:28]:28s} {st.median(ratio[g]):6.2f} {st.median(hits_pm[g]):7.1f}/min {up}  (in {len(ratio[g])})")
