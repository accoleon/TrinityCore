"""Every buff on the top retail Fury players on Nek'zali raid finder with its uptime, and the attack-speed effects
(aura 138 melee haste, 193 melee slow/haste, 319 melee haste 3, 189 rating mask 917504 haste) each one carries."""
import subprocess, json
from sl import sl, wcl
W = "/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"
def effects(s):
    out = subprocess.run([W, "--json", "find", "SpellEffect", "--where", "SpellID=%d" % s], capture_output=True, text=True).stdout
    try: rows = json.loads(out)
    except Exception: return []
    rows = rows if isinstance(rows, list) else rows.get("rows", [])
    return [(r.get("EffectAura"), r.get("EffectBasePoints"), r.get("EffectMiscValue1")) for r in rows if r.get("EffectAura") in (138, 193, 319, 318, 189, 240, 458)]
rows = wcl.query(sl.q_rankings(3470, 1, "dps", 1, "Warrior", "Fury"))["worldData"]["encounter"]["characterRankings"]["rankings"]
for r in rows[:2]:
    rep = r["report"]; p = next(p for p in sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"]))) if p["name"] == r["name"])
    t = wcl.query('{ reportData { report(code: "%s") { table(dataType: Buffs, fightIDs: [%d], sourceID: %d) } } }' % (rep["code"], rep["fightID"], p["id"]))["reportData"]["report"]["table"]["data"]
    tot = t.get("totalTime") or 1
    print("==", r["name"][:3])
    for a in sorted(t.get("auras", []), key=lambda a: -a.get("totalUptime", 0)):
        e = effects(a["guid"])
        if e: print("  %8d %-30s uptime %5.1f%% uses %3d %s" % (a["guid"], a["name"], 100 * a.get("totalUptime", 0) / tot, a.get("totalUses", 0), e))
