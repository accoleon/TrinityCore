# The Warcraft Logs raid finder kill time of Nek'zali the Soulcoiler (3470): the same fights `telemetry encounter --wcl`
# samples (characterRankings pages 1-5, seed 1, 30 kills), read from its response cache only.
import importlib.machinery, importlib.util, statistics, sys
root = sys.argv[1]
loader = importlib.machinery.SourceFileLoader("telemetry", root + "/tools/telemetry/telemetry")
spec = importlib.util.spec_from_loader("telemetry", loader)
tel = importlib.util.module_from_spec(spec)
sys.argv = ["telemetry"]
loader.exec_module(tel)
w = tel.TelWcl(tel.runtime_root() / "cache" / "warcraftlogs", offline=True)
wdiff = tel.wcllib.game_to_wcl_difficulty(17, tel.Fail)
fights = tel.sample_fights(w, 3470, wdiff, 30)
lens = []
for code, fid in fights:
    rep = w.query(tel.fights_query(code))["reportData"]["report"]
    f = next(x for x in rep["fights"] if x["id"] == fid)
    lens.append((f["endTime"] - f["startTime"]) / 1000)
    print(f"{code}#{fid} size={f['size']} kill={f['kill']} length={lens[-1]:.1f}s")
lens.sort()
med = statistics.median(lens)
print(f"wcl difficulty {wdiff}: {len(lens)} kills, min {lens[0]:.1f}s max {lens[-1]:.1f}s median {med:.1f}s, median x 1.25 = {med * 1.25:.1f}s")
