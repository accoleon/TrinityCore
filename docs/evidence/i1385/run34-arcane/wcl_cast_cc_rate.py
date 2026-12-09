"""Retail Arcane: per cast of Prismatic Bolt / Arcane Barrage (outside Arcane Soul), the share followed by a Clearcasting
gain at the same ms (+-5 ms, counting a gain at the cap), and Spellfire Sphere 448604 gains per damaging cast.
usage: python3 -I wcl_cast_cc_rate.py <encounter id> [n]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID = int(sys.argv[1]); N = int(sys.argv[2]) if len(sys.argv) > 2 else 10
cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "Mage", specName: "Arcane", page: 1) } } }'
             % EID)["worldData"]["encounter"]["characterRankings"]["rankings"]
casts = collections.Counter(); hit = collections.Counter(); sph = 0; dmgcasts = 0; minutes = 0.0
for r in sorted(cr, key=lambda r: r["amount"])[:N]:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } }'))["reportData"]["report"]["masterData"]
    sid = [a["id"] for a in pl["actors"] if a["name"] == name][0]
    evs, s = [], f["startTime"]
    while s:
        e = w.query(base % (code, 'events(fightIDs: [%d], sourceID: %d, startTime: %d, endTime: %d, dataType: All, limit: 10000) { data nextPageTimestamp }'
                            % (fid, sid, s, f["endTime"])))["reportData"]["report"]["events"]
        evs += e["data"]; s = e.get("nextPageTimestamp")
    minutes += (f["endTime"] - f["startTime"]) / 60000
    gains = [e["timestamp"] for e in evs if e.get("abilityGameID") == 263725 and e["type"] in ("applybuff", "applybuffstack")]
    caps = [e["timestamp"] for e in evs if e.get("abilityGameID") == 263725 and e["type"] == "refreshbuff"]
    spends = {e["timestamp"] for e in evs if e.get("abilityGameID") == 263725 and e["type"] in ("removebuffstack", "removebuff")}
    gains += [t for t in caps if not any(abs(t - x) <= 2 for x in spends) and not any(abs(t - g) <= 2 for g in gains)]
    soul = False
    for e in evs:
        ab, typ = e.get("abilityGameID"), e["type"]
        if ab == 451038 and e.get("targetID") == sid:
            soul = typ in ("applybuff", "refreshbuff") or (soul and typ != "removebuff")
        if ab == 448604 and typ in ("applybuff", "applybuffstack") and e.get("targetID") == sid:
            sph += 1
        if typ == "cast" and e.get("sourceID") == sid:
            if ab in (30451, 44425, 5143, 1295924, 153626, 321507, 365350):
                dmgcasts += 1
            key = {1295924: "Prismatic Bolt", 44425: "Arcane Barrage under Arcane Soul" if soul else "Arcane Barrage"}.get(ab)
            if key:
                casts[key] += 1
                if any(abs(g - e["timestamp"]) <= 5 for g in gains):
                    hit[key] += 1
for k in casts:
    print(f"{k}: {casts[k]} casts, {hit[k]} with a Clearcasting gain at the same ms = {100 * hit[k] / casts[k]:.0f}%")
print(f"Spellfire Sphere gains {sph} over {dmgcasts} damaging casts = {100 * sph / max(1, dmgcasts):.1f}% ({sph / minutes:.1f}/min)")
