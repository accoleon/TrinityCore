import json, sys, collections
d = json.load(open(sys.argv[1]))
for f in d:
    t0 = f["t0"]; T = lambda e: round((e["timestamp"] - t0) / 1000, 2)
    # twin positions from casts with resources (sourceID -> last x,y before 162.5)
    tw = {}
    for e in f["enemy_casts"]:
        if e.get("x") is not None and e.get("abilityGameID") in (1289192, 1288538, 1290336, 1290516, 1306872, 1294293, 1290956, 1291404, 1290809, 1295115):
            tw.setdefault((e["sourceID"], e["abilityGameID"] if T(e) > 165 else "pre"), (T(e), e["x"], e["y"]))
    # player last position before 162.5 and positions 162.5-168.5
    last = {}
    for e in f["dmg"]:
        if e.get("x") is None or T(e) > 162.5: continue
        last[e["targetID"]] = (T(e), e["x"], e["y"])
    print(f"== {f['code']}#{f['fight']}")
    print("  twins:", {str(k): v for k, v in tw.items()})
    xs = sorted(last.values())
    print("  players at <=162.5 (n=%d):" % len(xs), " ".join(f"({x/100:.0f},{y/100:.0f})" for _, x, y in xs))
    ap = [(T(e), e["type"], e.get("targetID"), e.get("x"), e.get("y")) for e in f["slick_debuffs"]][:12]
    print("  slick debuff events:", ap)
