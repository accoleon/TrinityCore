"""The last 420 s (Nalorakk) of every stored logged run from Warcraft Logs, one pickle: fetch.py OUT"""
import sys, json, glob, pickle, importlib.machinery, importlib.util
sys.dont_write_bytecode = True
sys.path[:0] = ["/home/accoleon/wowmidnight/tools/mplus-ref"]
ld = importlib.machinery.SourceFileLoader("mref", "/home/accoleon/wowmidnight/tools/mplus-ref/mplus-ref")
m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mref", ld)); sys.modules["mref"] = m; ld.exec_module(m)
w = m.make_wcl(False, 200, False)
WANT = [("Casts", "Enemies"), ("DamageTaken", "Friendlies"), ("Casts", "Friendlies"), ("Debuffs", "Friendlies"), ("Healing", "Friendlies"), ("Deaths", "Friendlies")]
out = {}
for f in sorted(glob.glob("/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json")):
    doc = json.load(open(f)); rid = f.split("/")[-1][:-5]; x = doc.get("wcl") or {}
    if x.get("status") != "matched": continue
    start, end = (x[k] - x["report_start_ms"] for k in ("fight_start_ms", "fight_end_ms"))
    head = f'{{ reportData {{ report(code: "{x["report"]}") {{ '
    try:
        act = {a["id"]: a for a in w.query(head + "masterData { actors { id name type subType gameID petOwner } abilities { gameID name type } } } } }")["reportData"]["report"]["masterData"]["actors"]}
        det = w.query(head + f"playerDetails(fightIDs: [{x['fight']}]) }} }} }}")["reportData"]["report"]["playerDetails"]["data"]["playerDetails"]
        pl = {p["id"]: (role, p["type"], (p.get("specs") or [{}])[0].get("spec")) for role, ps in det.items() for p in ps}
        ev = {}
        for t, h in WANT:
            at = max(start, end - 420000); ev[t, h] = []
            while at is not None:
                g = w.query(head + f"events(dataType: {t}, hostilityType: {h}, fightIDs: [{x['fight']}], startTime: {at}, endTime: {end}, includeResources: true, limit: 10000) {{ data nextPageTimestamp }} }} }} }}")["reportData"]["report"]["events"]
                ev[t, h] += g["data"]; at = g.get("nextPageTimestamp")
    except Exception as e: print(rid, type(e).__name__, str(e)[:120]); continue
    out[rid] = dict(lv=doc["mythic_level"], act=act, pl=pl, ev=ev, start=start, end=end)
    print(rid, "+%d" % doc["mythic_level"], len(pl), {k[0] + "/" + k[1][0]: len(v) for k, v in ev.items()}, flush=True)
    pickle.dump(out, open(sys.argv[1], "wb"))
print(w.points_line())
