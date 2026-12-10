import json, collections, sys
d = json.load(open(sys.argv[1])); CAST = int(sys.argv[2]) if len(sys.argv) > 2 else 117014
for p in d:
    ev = sorted(p["events"], key=lambda e: e["timestamp"])
    casts = [e for e in ev if e["type"] == "cast" and e.get("abilityGameID") == CAST]
    dmg = [e for e in ev if e["type"] == "damage"]
    print("==", p["name"], "casts", len(casts), "dur %.0f s" % ((p["t1"] - p["t0"]) / 1000))
    allhits = collections.Counter(e["abilityGameID"] for e in dmg)
    print("  damage ids:", ", ".join("%d x%d" % kv for kv in allhits.most_common(25)))
    per = collections.Counter()
    for c in casts[:]:
        w = [e for e in dmg if c["timestamp"] <= e["timestamp"] < c["timestamp"] + 1500 and e.get("targetID") == c.get("targetID")]
        per.update(collections.Counter(e["abilityGameID"] for e in w))
    print("  per cast within 1.5 s (same target):", ", ".join("%d %.2f" % (k, v / len(casts)) for k, v in per.most_common(12)))
    for c in casts[:3]:
        w = [(e["timestamp"] - c["timestamp"], e["type"], e.get("abilityGameID"), e.get("targetID"), e.get("hitType"), e.get("amount")) for e in ev if c["timestamp"] - 100 <= e["timestamp"] < c["timestamp"] + 1500 and e["type"] in ("damage", "cast", "applybuff", "removebuff", "begincast")]
        print("  cast at", c["timestamp"] - p["t0"], w)
