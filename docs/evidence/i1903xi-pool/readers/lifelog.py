"""lifelog.py RUN...: Holy Paladins of the stored logs (response cache): each Divine Shield 642 and each Lay on Hands on themselves: fight second, their
own health at their nearest cast before, what they cast in the 3 s before and after, a death within 15 s; how often Lay on Hands went at others"""
import importlib.machinery, importlib.util, sys, collections
ROOT = "/home/accoleon/wowmidnight/"
def load(n, p):
    l = importlib.machinery.SourceFileLoader(n, p); m = importlib.util.module_from_spec(importlib.util.spec_from_loader(n, l)); sys.modules[n] = m; l.exec_module(m); return m
sys.path[:0] = [ROOT + "tools/mplus-ref", ROOT + "tools/lib"]
M = load("mplus_ref", ROOT + "tools/mplus-ref/mplus-ref"); C = load("mplus_compare", ROOT + "tools/mplus-compare/mplus-compare")
CACHE = C.WclCache(C.runtime_root() / "cache" / "warcraftlogs")
LOH = {633, 471195}; count = collections.Counter()
for run in sys.argv[1:]:
    try: ref = C.resolve_ref(run, CACHE)
    except C.Fail as e: print(run, e); continue
    pl = ref.players()
    healers = [a for a in pl if pl[a]["role"] == "healer" and "Holy" in pl[a]["spec"]]
    if not healers: continue
    p = healers[0]
    ev = [e for e in [dict(e, t=ref.fs(e["timestamp"])) for e in ref.events("Casts", check=False)] if e.get("sourceID") == p and e.get("type") == "cast"]
    dead = [e["t"] for e in [dict(e, t=ref.fs(e["timestamp"])) for e in ref.events("Deaths", check=False)] if e.get("targetID") == p]
    count["logs"] += 1; count["healer deaths"] += len(dead)
    for i, e in enumerate(ev):
        a = e["abilityGameID"]
        if a not in LOH and a != 642: continue
        own = a == 642 or e.get("targetID") == p
        count["Divine Shield" if a == 642 else "Lay on Hands on itself" if own else "Lay on Hands on another"] += 1
        if not own: continue
        hp = next((100 * x["hitPoints"] / x["maxHitPoints"] for x in reversed(ev[:i + 1]) if x.get("maxHitPoints") and x.get("resourceActor") == 1), -1)
        print(run, "642" if a == 642 else "633", round(e["t"], 1), f"health {hp:.0f}%", "casts", [(round(x["t"] - e["t"], 1), x["abilityGameID"]) for x in ev if abs(x["t"] - e["t"]) <= 3 and x is not e],
              "dies", [round(t - e["t"], 1) for t in dead if 0 <= t - e["t"] < 15])
print(dict(count))
