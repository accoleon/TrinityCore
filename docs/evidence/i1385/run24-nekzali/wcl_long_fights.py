# Nek'zali fights of any difficulty and outcome in the report codes `telemetry encounter --wcl` samples, from its response
# cache: the ones longer than 80 s (they reach a second Soulcoil Ignition if it comes 74.5 s after the first).
import importlib.machinery, importlib.util, sys, json
root = sys.argv[1]
loader = importlib.machinery.SourceFileLoader("telemetry", root + "/tools/telemetry/telemetry")
spec = importlib.util.spec_from_loader("telemetry", loader); tel = importlib.util.module_from_spec(spec); sys.argv = ["telemetry"]; loader.exec_module(tel)
w = tel.TelWcl(tel.runtime_root() / "cache" / "warcraftlogs", offline=True)
codes = set()
for wdiff in (1, 3, 4, 5):
    for page in range(1, 6):
        try:
            cr = w.query(tel.rankings_query(3470, wdiff, page))["worldData"]["encounter"]["characterRankings"]
        except Exception:
            break
        codes.update(x["report"]["code"] for x in cr.get("rankings", []))
out = []
for code in sorted(codes):
    try:
        rep = w.query(tel.fights_query(code))["reportData"]["report"]
    except Exception:
        continue
    for f in rep["fights"]:
        if f["encounterID"] == 3470 and (f["endTime"] - f["startTime"]) > 80000:
            out.append((code, f["id"], f["difficulty"], f["kill"], round((f["endTime"] - f["startTime"]) / 1000, 1), f.get("bossPercentage")))
for o in sorted(out, key=lambda o: -o[4]):
    print(*o)
print(len(codes), "reports,", len(out), "fights over 80 s")
