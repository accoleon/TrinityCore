"""Nek'zali (encounter 3470) raid finder players per spec in the reference item level band: secondary ratings,
their median, and the player nearest that median (whole loadout as SimulationCraft lines)."""
import json, statistics, sys
from sl import sl, wcl
SPECS = [("Warrior","Fury","dps"),("Warrior","Arms","dps"),("Warrior","Protection","dps"),("Paladin","Holy","hps"),
 ("Paladin","Retribution","dps"),("Hunter","BeastMastery","dps"),("Hunter","Marksmanship","dps"),("Hunter","Survival","dps"),
 ("Rogue","Outlaw","dps"),("Priest","Discipline","hps"),("DeathKnight","Unholy","dps"),("Shaman","Elemental","dps"),
 ("Shaman","Restoration","hps"),("Mage","Arcane","dps"),("Mage","Frost","dps"),("Warlock","Affliction","dps"),
 ("Monk","Mistweaver","hps"),("Monk","Windwalker","dps"),("Druid","Balance","dps"),("DemonHunter","Vengeance","dps"),
 ("Evoker","Devastation","dps"),("Evoker","Preservation","hps")]
import os
LO, HI, PER = 325, 331, int(os.environ.get("PER", "10"))
STATS = ("Crit", "Haste", "Mastery", "Versatility")
only = sys.argv[1:]
out = {}
for cls, spec, metric in SPECS:
    if only and spec not in only: continue
    rows = []
    for page in (1, 2):
        try:
            rows += wcl.query(sl.q_rankings(3470, 1, metric, page, cls, spec))["worldData"]["encounter"]["characterRankings"]["rankings"]
        except Exception as e:
            print("rankings", cls, spec, page, e, file=sys.stderr)
    band = [r for r in rows if LO <= (r.get("bracketData") or 0) <= HI]
    step = max(1, len(band) // PER)
    pick = band[::step][:PER]
    players = []
    for r in pick:
        rep = r["report"]
        try:
            ps = sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"])))
        except Exception as e:
            print("details", e, file=sys.stderr); continue
        p = next((p for p in ps if p.get("name") == r["name"]), None)
        if not p: continue
        ci = sl.cinfo(p); st = ci.get("stats") or {}
        if not st or len(ci.get("gear") or []) < 14: continue
        rec = {k: st.get(k, {}).get("max", 0) for k in STATS + ("Item Level",)}
        rec["amount"] = int(r["amount"]); rec["report"] = rep["code"]; rec["fight"] = rep["fightID"]
        rec["gear"] = sl.gear_lines(ci.get("gear"))
        players.append(rec)
    if not players: print(cls, spec, "no players", file=sys.stderr); continue
    med = {k: statistics.median(p[k] for p in players) for k in STATS + ("Item Level",)}
    def dist(p): return max(abs(p[k] - med[k]) / max(med[k], 300) for k in STATS)
    best = min(players, key=dist)
    out[cls + "-" + spec] = {"n": len(players), "band_rows": len(band), "median": med, "nearest": best,
                             "players": [{k: p[k] for k in STATS + ("Item Level", "amount", "report", "fight")} for p in players]}
    print("%-12s %-13s n %2d ilvl %5.1f crit %6.0f haste %6.0f mastery %6.0f vers %6.0f | nearest %s/%d ilvl %d c%d h%d m%d v%d" % (
        cls, spec, len(players), med["Item Level"], med["Crit"], med["Haste"], med["Mastery"], med["Versatility"],
        best["report"], best["fight"], best["Item Level"], best["Crit"], best["Haste"], best["Mastery"], best["Versatility"]), flush=True)
json.dump(out, open("../wcl-stats.json" if not only else "../wcl-stats-%s.json" % "-".join(only), "w"), indent=1)
