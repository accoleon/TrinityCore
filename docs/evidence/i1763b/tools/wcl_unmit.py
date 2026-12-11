"""Per creature and ability: mean unmitigatedAmount and mean amount+absorbed of the damage players took (hits only),
the hit-type split, and per hit target-role share. Uses the events cached by wcl_trash.py."""
import sys, collections, statistics
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
from wcl import Wcl
w = Wcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
code = sys.argv[1]; fights = [int(x) for x in sys.argv[2].split(",")]
meta = w.query("""{ reportData { report(code: "%s") { fights { id startTime endTime }
  masterData { actors { id gameID name type petOwner } abilities { gameID name } } } } }""" % code)["reportData"]["report"]
actors = {a["id"]: a for a in meta["masterData"]["actors"]}
fspan = {f["id"]: (f["startTime"], f["endTime"]) for f in meta["fights"]}
def events(dt, host, fid):
    s, e = fspan[fid]; out = []
    while s is not None:
        q = """{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }""" % (code, dt, host, fid, s, e)
        r = w.query(q)["reportData"]["report"]["events"]
        out += r["data"]; s = r["nextPageTimestamp"]
    return out
acc = collections.defaultdict(lambda: dict(unmit=[], taken=[], tick=0, n=0))
for fid in fights:
    for ev in events("DamageTaken", "Friendlies", fid):
        if ev.get("type") != "damage": continue
        src = actors.get(ev.get("sourceID"), {})
        if src.get("type") != "NPC": continue
        a = acc[(src["name"], ev["abilityGameID"])]
        a["n"] += 1
        if ev.get("tick"): a["tick"] += 1
        if ev.get("hitType") in (7, 8, 10): continue  # parry/dodge/miss-like
        if "unmitigatedAmount" in ev: a["unmit"].append(ev["unmitigatedAmount"])
        a["taken"].append(ev.get("amount", 0) + ev.get("absorbed", 0))
for (name, aid), a in sorted(acc.items()):
    if name == "Environment": continue
    um = a["unmit"]; tk = a["taken"]
    print(name, aid, "n", a["n"], "ticks", a["tick"], "unmit_mean", round(statistics.mean(um)) if um else None,
          "unmit_median", round(statistics.median(um)) if um else None, "taken_mean", round(statistics.mean(tk)) if tk else None)
