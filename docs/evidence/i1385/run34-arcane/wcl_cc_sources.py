"""Retail Arcane: each Clearcasting 263725 gain of the low ranked players of an encounter, classified by its source.
usage: python3 -I wcl_cc_sources.py <encounter id> [n] [--buffs]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID = int(sys.argv[1]); N = int(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].isdigit() else 10
BUFFS = "--buffs" in sys.argv
CC, MISSILES, MISSILE_WAVE, BARRAGE, BLAST, PBOLT, TOM, SURGE, METEORITE = 263725, 5143, 7268, 44425, 30451, 1295924, 321507, 365350, 449569
cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "Mage", specName: "Arcane", page: 1) } } }'
             % EID)["worldData"]["encounter"]["characterRankings"]["rankings"]
rows = sorted(cr, key=lambda r: r["amount"])[:N]
total = collections.Counter(); new_total = collections.Counter(); minutes = 0.0; casts = collections.Counter(); waves = 0
landings = 0; buffs_seen = collections.Counter(); wave_pos = collections.Counter()
for r in rows:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } abilities { gameID name } }'))["reportData"]["report"]["masterData"]
    names = {a["gameID"]: a["name"] for a in pl["abilities"]}
    ids = [a["id"] for a in pl["actors"] if a["name"] == name]
    if not ids:
        continue
    sid = ids[0]
    evs, s = [], f["startTime"]
    while s:
        e = w.query(base % (code, 'events(fightIDs: [%d], sourceID: %d, startTime: %d, endTime: %d, dataType: All, limit: 10000) { data nextPageTimestamp }'
                            % (fid, sid, s, f["endTime"])))["reportData"]["report"]["events"]
        evs += e["data"]; s = e.get("nextPageTimestamp")
    dur = (f["endTime"] - f["startTime"]) / 60000; minutes += dur
    soul = False; lastcast = {}; last_meteor = -10**9; channel_start = None; wave_in_channel = 0; next_meteor = {}
    # the next Meteorite hit after each event index, to tell a gain that lands with a Meteorite
    nxt = 10**15
    for i in range(len(evs) - 1, -1, -1):
        e = evs[i]
        if e.get("sourceID") == sid and e["type"] == "damage" and e.get("abilityGameID") == METEORITE:
            nxt = e["timestamp"]
        next_meteor[i] = nxt
    per = collections.Counter()
    for i, e in enumerate(evs):
        t, typ, ab = e["timestamp"], e["type"], e.get("abilityGameID")
        if e.get("sourceID") != sid:
            continue
        if typ in ("applybuff", "removebuff") and e.get("targetID") == sid:
            if BUFFS and typ == "applybuff":
                buffs_seen[f"{ab} {names.get(ab, ab)}"] += 1
            if names.get(ab) == "Arcane Soul":
                soul = typ == "applybuff"
        if typ == "cast":
            lastcast[ab] = t; casts[names.get(ab, ab)] += 1
            channel_start = t if ab == MISSILES else None
            wave_in_channel = 0
        if typ == "begincast":
            channel_start = None
        if typ == "damage" and ab == METEORITE:
            if t - last_meteor > 20:
                landings += 1
            last_meteor = t
        if typ == "damage" and ab == MISSILE_WAVE:
            waves += 1; wave_in_channel += 1
        # WCL logs a stack spent by Arcane Missiles as removebuffstack + refreshbuff at the same ms, and a stack gained at the
        # cap as applybuffstack + refreshbuff: neither refreshbuff is a gain of its own.
        if ab == CC and typ == "refreshbuff" and any(abs(x["timestamp"] - t) <= 2 and x.get("abilityGameID") == CC
                                                     and x["type"] in ("removebuffstack", "applybuffstack", "applybuff")
                                                     for x in evs[max(0, i - 4):i + 4]):
            continue
        if ab == CC and typ in ("applybuff", "applybuffstack", "refreshbuff") and e.get("targetID") == sid:
            # WCL can log the gain before the cast that caused it, at the same ms
            same_ms = {x.get("abilityGameID"): t for x in evs[max(0, i - 6):i + 6]
                       if x["type"] == "cast" and x.get("sourceID") == sid and abs(x["timestamp"] - t) <= 5}
            def near(a, ms):
                return a in same_ms or (a in lastcast and 0 <= t - lastcast[a] <= ms)
            if near(TOM, 150): src = "Touch of the Magi (Aegwynn's Technique)"
            elif near(SURGE, 150): src = "Arcane Surge"
            elif near(BARRAGE, 800) and soul: src = "Arcane Barrage under Arcane Soul"
            elif PBOLT in same_ms: src = "Prismatic Bolt"
            elif BLAST in same_ms: src = "Arcane Blast cast"
            elif BARRAGE in same_ms or near(BARRAGE, 150): src = "Arcane Barrage cast"
            elif near(PBOLT, 800): src = "Prismatic Bolt"
            elif 0 <= t - last_meteor <= 30 or 0 <= next_meteor[i] - t <= 30: src = "Meteorite landing (Pyrocosm)"
            elif channel_start is not None: src = f"during a Missiles channel"; wave_pos[wave_in_channel] += 1
            else:
                latest = max(lastcast.items(), key=lambda kv: kv[1]) if lastcast else (None, 0)
                src = f"other, last cast {names.get(latest[0], latest[0])}"
            per[src] += 1; total[src] += 1
            if typ != "refreshbuff":
                new_total[src] += 1
    print(f"  {name}: {dur * 60:.0f} s, {sum(per.values())} gains: {dict(per.most_common())}")
print(f"\n{len(rows)} players, {minutes:.1f} min; gains/min incl refresh {sum(total.values()) / minutes:.1f}, new stacks/min {sum(new_total.values()) / minutes:.1f}")
print("source                                              gains/min  new-stacks/min")
for k, v in total.most_common():
    print(f"  {k:50s} {v / minutes:6.2f}   {new_total[k] / minutes:6.2f}")
print(f"Missiles waves/min {waves / minutes:.1f}; casts/min:", {k: round(v / minutes, 2) for k, v in casts.most_common(12)})
print(f"Meteorite landings/min {landings / minutes:.1f} (hits more than 20 ms apart)")
print("gains during a Missiles channel by waves landed before the gain:", dict(sorted(wave_pos.items())))
if BUFFS:
    for k, v in buffs_seen.most_common(40):
        print(f"  {v:5d} {k}")
