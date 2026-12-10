"""Retail Fury on Nek'zali raid finder: white swings per minute (DamageDone ability 1, hits + misses), Rampage casts per
minute, and weapon speeds, for the top rankings rows."""
import json
from sl import sl, wcl
rows = wcl.query(sl.q_rankings(3470, 1, "dps", 1, "Warrior", "Fury"))["worldData"]["encounter"]["characterRankings"]["rankings"]
for r in rows[:6]:
    rep = r["report"]; p = next(p for p in sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"]))) if p["name"] == r["name"])
    t = wcl.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d], sourceID: %d) } } }' % (rep["code"], rep["fightID"], p["id"]))["reportData"]["report"]["table"]["data"]
    c = wcl.query('{ reportData { report(code: "%s") { table(dataType: Casts, fightIDs: [%d], sourceID: %d) } } }' % (rep["code"], rep["fightID"], p["id"]))["reportData"]["report"]["table"]["data"]
    mins = t["totalTime"] / 60000
    melee = next((e for e in t["entries"] if e["guid"] == 1), {})
    ramp = next((e for e in c["entries"] if e["guid"] == 184367), {})
    sw = melee.get("hitCount", 0) + melee.get("missCount", 0)
    print("%s dps %d: %.1f min, melee hits %d misses %d -> %.1f swings/min, Rampage %.1f/min, haste %s, uses %s" % (r["name"][:3], r["amount"], mins,
          melee.get("hitCount", 0), melee.get("missCount", 0), sw / mins, ramp.get("total", 0) / mins, sl.cinfo(p)["stats"]["Haste"]["max"], melee.get("uses")))
