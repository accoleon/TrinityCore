#!/usr/bin/env python3
"""Per build, over the first N seconds of each party's keystone (Group.run.keystone running): deaths (Combat.death.died),
tank deaths, wipes (Group.wipe.wipe), the Brewmaster's casts per in-window minute of Keg Smash, Breath of Fire, Tiger
Palm, Celestial Infusion and Purifying Brew, Spirit of Hunger kills.
usage: stand_survival.py DB RUN SUFFIX_GLOB [SECONDS=270]   (SUFFIX_GLOB e.g. '[np][a-i]')"""
import json, sqlite3, sys
db, run, glob = sys.argv[1], int(sys.argv[2]), sys.argv[3]
secs = float(sys.argv[4]) if len(sys.argv) > 4 else 270.0
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(c.execute("select guid, name from bot"))
start = {}
for t, p in c.execute("select t, payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone'", (run,)):
    j = json.loads(p)
    if j.get("result") == "running" and j["group"] not in start:
        start[j["group"]] = t
# party of a bot: its group from any Group row is not on the bot row; use the earliest keystone row's holder suffix
sfx_start = {}
for t, p in c.execute("select t, payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone'", (run,)):
    j = json.loads(p)
    if j.get("result") == "holder" and j.get("holder") and j["group"] in start:
        sfx_start[j["holder"][-2:]] = (start[j["group"]], j["group"])
import fnmatch
sfx_start = {s: v for s, v in sfx_start.items() if fnmatch.fnmatch(s, glob)}
group_sfx = {g: s for s, (t, g) in sfx_start.items()}
deaths = tank = spirit = 0
for g, t, p in c.execute("select guid, t, payload from event where run_id=? and subsystem='Combat' and feature='death' and type='died'", (run,)):
    n = names.get(g, "")
    s = n[-2:]
    if s in sfx_start and 0 <= t - sfx_start[s][0] <= secs * 1000:
        deaths += 1
        tank += n.startswith("Viadok")
        spirit += json.loads(p).get("killer_name") == "Spirit of Hunger"
wipes = 0
for t, p in c.execute("select t, payload from event where run_id=? and subsystem='Group' and feature='wipe' and type='wipe'", (run,)):
    g = json.loads(p)["group"]
    if g in group_sfx and 0 <= t - start[g] <= secs * 1000:
        wipes += 1
casts = {121253: 0, 115181: 0, 100780: 0, 1241059: 0, 119582: 0}
for g, t, p in c.execute("select guid, t, payload from event where run_id=? and subsystem='Combat' and feature='rotation' and type='cast_verified'", (run,)):
    n = names.get(g, "")
    if not n.startswith("Viadok") or n[-2:] not in sfx_start:
        continue
    if 0 <= t - sfx_start[n[-2:]][0] <= secs * 1000:
        sp = json.loads(p).get("spell")
        if sp in casts:
            casts[sp] += 1
P = len(sfx_start)
print(f"parties {P} window {secs:.0f} s: deaths {deaths} ({deaths/P:.2f}/party), tank deaths {tank}, by Spirit of Hunger {spirit}, wipes {wipes}")
print("Brewmaster casts per party in the window: " + ", ".join(f"{k} {v/P:.1f}" for k, v in
      zip(["Keg Smash", "Breath of Fire", "Tiger Palm", "Celestial Infusion", "Purifying Brew"], casts.values())))
