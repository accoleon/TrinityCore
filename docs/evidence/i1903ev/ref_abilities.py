#!/usr/bin/env python3
"""Per kill and boss ability in retail: casts, direct hits, ticks, hits per cast, unmitigated and taken sizes by member. usage: ref_abilities.py kills.json"""
import collections, json, statistics as st, sys
kills = json.load(open(sys.argv[1]))
N = {1234681: "Ravenous", 1235125: "Hearty", 1234734: "Supplies", 1245593: "Putrid", 1234846: "Spores", 1234021: "Earthslam", 1235129: "Boneslam", 1235405: "Bonespiked", 1: "Melee"}
for k in kills:
    print(f"== {k['run']} +{k['level']} {k['dur']:.0f} s")
    ec = collections.defaultdict(list)
    for e in k["ecasts"]:
        if e["type"] == "cast": ec[e["abilityGameID"]].append(e["t"])
    print("  casts", {N.get(a, k["abilities"].get(str(a), a)): [round(t, 1) for t in v] for a, v in ec.items() if len(v) < 14})
    boss = {i for i, g in k["npc"].items() if g == 241812}
    by = collections.defaultdict(list)
    for e in k["taken"]:
        if e["abilityGameID"] in N and str(e["sourceID"]) in boss: by[(e["abilityGameID"], bool(e.get("tick")))].append(e)
    for (a, tick), v in sorted(by.items()):
        n = collections.Counter(k["players"].get(str(e["targetID"]), "?").split("-")[1][:6] for e in v)
        um = [e["unmitigatedAmount"] for e in v if e.get("unmitigatedAmount")]
        tk = [e.get("amount", 0) + e.get("absorbed", 0) for e in v]
        print(f"  {N[a]:11s}{'tick' if tick else 'hit ':5s} n {len(v):4d} unmit {st.median(um) / 1e3 if um else 0:6.0f}k taken+abs {st.median(tk) / 1e3:6.0f}k total/member {sum(tk) / 5e3:7.0f}k absorbed {sum(e.get('absorbed', 0) for e in v) / max(1, sum(tk)):4.0%} {dict(n)}")
