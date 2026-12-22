#!/usr/bin/env python3
"""The Hoardmonger pulls of the cached +LEVEL and higher retail runs with the carried packs: every event from BEFORE s ahead of the boss's
pull to AFTER s into it, creature instances kept. Usage: refwindow.py OUT.json [LEVEL=21] [BEFORE=50] [AFTER=300]"""
import importlib.machinery, importlib.util, json, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); loader.exec_module(mpc)
out, level, before, after = sys.argv[1], *(int(x) for x in (sys.argv[2:] + ["21", "50", "300"][len(sys.argv) - 2:]))
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"); kills = []
for path in sorted((ROOT / "docs/reference/mplus/den-of-nalorakk").glob("*.json")):
    rec = json.loads(path.read_text())
    if rec["mythic_level"] < level: continue
    ref = mpc.resolve_ref(str(rec["run_id"]), cache)
    p = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo = p["fight_start_s"]; hi = min(p["fight_end_s"], lo + after)
    actors, abilities = ref.master(); players = ref.players(); ev = {}
    for kind, host in [("DamageTaken", "Friendlies"), ("DamageDone", "Friendlies"), ("Casts", "Enemies"), ("Casts", "Friendlies"), ("Healing", "Friendlies"),
                       ("Interrupts", "Friendlies"), ("Deaths", "Friendlies"), ("Buffs", "Friendlies"), ("Debuffs", "Enemies")]:
        try: ev[kind + host[0]] = [dict(e, t=round(ref.fs(e["timestamp"]) - lo, 3)) for e in ref.events(kind, host, lo - before, hi)]
        except mpc.Fail as err: print(rec["mythic_level"], kind, host, str(err)[:200])
    kills.append(dict(run=rec["run_id"], level=rec["mythic_level"], dur=p["fight_end_s"] - lo, players={str(k): v["spec"] for k, v in players.items()},
                      npc={str(k): [v.get("gameID"), v.get("name")] for k, v in actors.items() if v.get("type") == "NPC"},
                      pets={str(k): v.get("petOwner") for k, v in actors.items() if v.get("petOwner")}, abilities={str(k): v for k, v in abilities.items()}, ev=ev))
    print(rec["run_id"], "+%d" % rec["mythic_level"], {k: len(v) for k, v in ev.items()}, sorted(kills[-1]["players"].values()))
json.dump(kills, open(out, "w"))
