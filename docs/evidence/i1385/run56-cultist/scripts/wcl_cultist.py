"""Damage players take from Latent Cultist 1288554 in Warcraft Logs Nek'zali (3470) raid finder kills: per fight, the
largest and median player totals, ticks and the share of the fight; then the medians over the fights."""
import importlib.machinery, importlib.util, sys, statistics
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
fights_wanted = int(sys.argv[1]) if len(sys.argv) > 1 else 12
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
seen, fights = set(), []
for cls, spec in (("Shaman", "Elemental"), ("Warlock", "Affliction"), ("Mage", "Frost")):
    for page in (1, 2):
        rows = wcl.query(sl.q_rankings(3470, 1, "dps", page, cls, spec))["worldData"]["encounter"]["characterRankings"].get("rankings") or []
        for r in rows:
            rep = r.get("report") or {}
            key = (rep.get("code"), rep.get("fightID"))
            if key[0] and key not in seen:
                seen.add(key); fights.append(key)
        if len(fights) >= fights_wanted: break
    if len(fights) >= fights_wanted: break
top, med, ticks_top, per_fight = [], [], [], []
for code, fid in fights[:fights_wanted]:
    q = ('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime kill } '
         'table(dataType: DamageTaken, fightIDs: [%d], abilityID: 1288554) } } }' % (code, fid, fid))
    rep = wcl.query(q)["reportData"]["report"]
    f = rep["fights"][0]
    dur = (f["endTime"] - f["startTime"]) / 1000
    ents = [e for e in (rep["table"]["data"].get("entries") or []) if e.get("type") not in ("Pet", "NPC")]
    totals = sorted(((e.get("total", 0), e.get("hitCount", 0) + e.get("tickCount", 0), e.get("name")) for e in ents), reverse=True)
    n = len(ents)
    biggest = totals[0] if totals else (0, 0, "-")
    median_all = statistics.median([t[0] for t in totals]) if totals else 0
    top.append(biggest[0]); med.append(median_all); ticks_top.append(biggest[1])
    print(f"{code}#{fid} kill={f['kill']} {dur:6.1f}s players_hit={n:2d} top={biggest[0]/1e6:6.2f}M ({biggest[1]} hits, {biggest[2]}) "
          f"second={(totals[1][0]/1e6 if n > 1 else 0):5.2f}M median_hit={median_all/1e6:5.2f}M")
print(f"fights {len(top)}: median of the largest player total {statistics.median(top)/1e6:.2f}M (max {max(top)/1e6:.2f}M), "
      f"median of the per-fight median {statistics.median(med)/1e6:.2f}M, median top hits {statistics.median(ticks_top)}")
print(sl.points_line(wcl))
