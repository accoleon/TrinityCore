"""Heal per member over the summed damage of the same Divine Guidance spend, neither critical; the buffs that go with a value."""
from lib import *
for run in RUNS:
    r = ref(run); h = healer(r)
    D = [e for e in r.events("DamageDone") if e.get("sourceID") == h and e.get("abilityGameID") == 433808]
    H = [e for e in r.events("Healing", check=False) if e.get("sourceID") == h and e.get("abilityGameID") == 1310389 and e["type"] == "heal"]
    out = collections.defaultdict(list); one = []
    for e in H:
        g = [d for d in D if abs(d["timestamp"] - e["timestamp"]) < 40]
        if not g or e.get("hitType") == 2 or any(d.get("hitType") == 2 for d in g): continue
        s = sum(d["amount"] + d.get("absorbed", 0) for d in g); a = e["amount"] + e.get("overheal", 0) + e.get("absorbed", 0)
        aw = ".31884." in "." + (e.get("buffs") or "")
        out[(e["targetID"] == h, aw)].append(a / s)
        if len(g) == 1: one.append((round(s), a, round(a / s, 3), g[0].get("unmitigatedAmount"), e["targetID"], g[0].get("mitigated"), aw))
    for k, v in out.items(): print(run, "self,avenging", k, len(v), [round(sorted(v)[int(len(v) * f)], 3) for f in (0, .1, .25, .5, .75, .9)])
    print(sorted(one)[:12])
out = []; per = collections.defaultdict(list)
for P in parties():
    h = our_healer(P); D = [(t, x) for t, _, x in kinds(P, h, "damage", "done", P.start, P.last) if x["spell"] == 433808]
    for t, _, x in kinds(P, h, "heal", "done", P.start, P.last):
        if x["spell"] != 1310389 or x["crit"]: continue
        g = [d for u, d in D if abs(u - t) < 40]
        if len(g) != 1 or g[0]["crit"]: continue
        out.append(round(x["amount"] / g[0]["amount"], 3)); per[x["target"][:6]].append(out[-1])
print("ours", len(out), collections.Counter(out).most_common(12)); print({k: collections.Counter(v).most_common(3) for k, v in per.items()})
