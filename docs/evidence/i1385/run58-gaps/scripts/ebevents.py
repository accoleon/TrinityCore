"""Per-cast hits of Elemental Blast (and Lightning Bolt) for Nek'zali raid finder Elemental shamans: casts, damage
events of every ability by id in the 2 s after each cast. usage: python3 -I ebevents.py <n players>"""
import importlib.machinery, importlib.util, json, sys, collections
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
specs, talents = sl.Specs(sl.DB2_DIR), sl.Talents(sl.DB2_DIR)
rows = wcl.query(sl.q_rankings(3470, 1, "dps", 1, "Shaman", "Elemental"))["worldData"]["encounter"]["characterRankings"]["rankings"]
N = int(sys.argv[1]); n = 0; out = []
for r in rows:
    rep = r.get("report") or {}
    code, fid = rep["code"], rep["fightID"]
    players = sl.players_of(wcl.query(sl.q_player_details(code, fid)))
    p = next((p for p in players if p.get("name") == r["name"]), None)
    if not p: continue
    f = wcl.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (code, fid))["reportData"]["report"]["fights"][0]
    evs = []
    for dt in ("Casts", "DamageDone", "Buffs"):
        st = f["startTime"]
        while st is not None:
            q = ('{ reportData { report(code: "%s") { events(fightIDs: [%d], sourceID: %d, dataType: %s, startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (code, fid, p["id"], dt, st, f["endTime"]))
            e = wcl.query(q)["reportData"]["report"]["events"]
            evs += e["data"]; st = e["nextPageTimestamp"]
    lo = sl.loadout_of(p, specs, talents)
    out.append({"name": r["name"], "code": code, "fight": fid, "talents": lo and lo["talents"], "events": evs, "t0": f["startTime"], "t1": f["endTime"]})
    n += 1
    if n >= N: break
json.dump(out, open("/tmp/r58/ele-events.json", "w"))
print("players", n, sl.points_line(wcl))
