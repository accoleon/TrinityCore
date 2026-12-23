"""The logged Holy Lights begun at a member of 90 percent or more that a strike of 15 percent or more hit before the landing: Infusion of
Light 54149 and Avenging Wrath 31884 on the paladin then, its Holy Power, and the next two casts."""
from lib import *
from ahead import hp_track, at
for run in RUNS:
    r = ref(run); h = healer(r); pl = r.players(); H = hp_track(r, pl); ab = r.master()[1]
    C = [e for e in r.events("Casts") if e.get("sourceID") == h]; dmg = [e for e in r.events("DamageTaken") if e.get("targetID") in pl]
    for i, e in enumerate(C):
        if e["type"] != "begincast" or e["abilityGameID"] != 82326: continue
        n = next((x for x in C[i + 1:] if x["type"] == "cast" and x["abilityGameID"] == 82326), None)
        if not n or n["timestamp"] - e["timestamp"] > 3000 or n.get("targetID") not in pl: continue
        g = n["targetID"]; mx = next((x["maxHitPoints"] for x in dmg if x["targetID"] == g and x.get("maxHitPoints")), 1e6)
        L = [x for x in dmg if x["targetID"] == g and e["timestamp"] < x["timestamp"] <= n["timestamp"]]
        if at(H[g], e["timestamp"]) < 90 or 100 * sum(x.get("amount", 0) for x in L) / mx < 15: continue
        buffs = next((x.get("buffs") for x in reversed(C[:i + 1]) if x.get("buffs")), "") or ""
        hp = next(([c["amount"] for c in x["classResources"] if c["type"] == 9] for x in reversed(C[:i + 1]) if any(c["type"] == 9 for c in x.get("classResources") or [])), None)
        later = [ab.get(x["abilityGameID"]) for x in C[C.index(n) + 1:] if x["type"] == "cast" and x["abilityGameID"] in (19750, 82326, 85673, 415091, 20473, 275773)][:3]
        big = max(L, key=lambda x: x.get("amount", 0))
        print(run, round(r.fs(e["timestamp"])), "bar", (n["timestamp"] - e["timestamp"]) / 1e3, "strike after", (big["timestamp"] - e["timestamp"]) / 1e3, "infusion", "54149" in buffs, "holy power", hp, later)
