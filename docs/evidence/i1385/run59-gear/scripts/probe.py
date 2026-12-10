import json
from sl import sl, wcl
rows = wcl.query(sl.q_rankings(3470, 1, "dps", 1, "Warrior", "Fury"))["worldData"]["encounter"]["characterRankings"]
print(rows.keys(), rows.get("count"), rows.get("hasMorePages"))
r=rows["rankings"][0]; print(json.dumps(r)[:800])
print([ (x.get("bracketData"), int(x["amount"])) for x in rows["rankings"][:100]])
rep=r["report"]; p=[p for p in sl.players_of(wcl.query(sl.q_player_details(rep["code"],rep["fightID"]))) if p["name"]==r["name"]][0]
ci=sl.cinfo(p); print(ci.keys()); print(ci.get("stats"))
