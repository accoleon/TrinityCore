#!/usr/bin/env python3
"""The Hoardmonger's pull of every cached retail run of LEVEL or above, from the Warcraft Logs response cache only.

usage: refkills.py OUT.json [LEVEL]   (writes the pulls; the other ref_*.py read OUT.json)
"""
import importlib.machinery
import importlib.util
import json
import sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = importlib.util.spec_from_loader("mpc", loader)
mpc = importlib.util.module_from_spec(spec)
loader.exec_module(mpc)

out, level = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 15
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
kills = []
for path in sorted((ROOT / "docs/reference/mplus/den-of-nalorakk").glob("*.json")):
    rec = json.loads(path.read_text())
    if rec["mythic_level"] < level:
        continue
    try:
        ref = mpc.resolve_ref(str(rec["run_id"]), cache)
        pull = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207)
        lo, hi = pull["fight_start_s"], pull["fight_end_s"]
        actors, abilities = ref.master()
        players = ref.players()
        keep = ("type", "sourceID", "targetID", "abilityGameID", "amount", "absorbed", "unmitigatedAmount", "mitigated", "hitType", "overkill",
                "hitPoints", "maxHitPoints", "x", "y", "tick", "buffs", "resourceActor", "facing", "stack")
        def take(kind, host):
            return [dict(t=round(ref.fs(e["timestamp"]) - lo, 3), **{k: e[k] for k in keep if k in e})
                    for e in ref.events(kind, host, lo - 5, hi)]
        kill = dict(run=rec["run_id"], level=rec["mythic_level"], affixes=[a if isinstance(a, str) else a.get("name") for a in rec["affixes"]],
                    dur=hi - lo, players={str(k): v["spec"] for k, v in players.items()},
                    npc={str(k): v.get("gameID") for k, v in actors.items() if v.get("type") == "NPC"},
                    taken=take("DamageTaken", "Friendlies"), ecasts=take("Casts", "Enemies"), pcasts=take("Casts", "Friendlies"),
                    abilities={str(k): v for k, v in abilities.items()})
        kill["pos"] = {k: [[round(r[0] - lo, 2), *r[1:]] for r in v if lo - 3 <= r[0] <= hi] for k, v in ref.positions().items()
                       if int(k.split(".")[0]) in players or actors.get(int(k.split(".")[0]), {}).get("gameID") == 241812}
        kills.append(kill)
        print(rec["run_id"], "+%d" % rec["mythic_level"], f"{hi - lo:.0f} s", kill["affixes"], sorted(kill["players"].values()),
              len(kill["taken"]), len(kill["ecasts"]), len(kill["pcasts"]))
    except (mpc.Fail, StopIteration) as err:
        print(rec["run_id"], "+%d" % rec["mythic_level"], "left out:", err)
json.dump(kills, open(out, "w"))
