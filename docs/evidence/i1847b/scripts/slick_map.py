"""Per raid finder fight: every player position sample 168.5-190 s labelled by whether that player carried Noxious Slick
(1309471, from either twin) at that instant (apply/remove intervals), printed as a 2-yd grid over x 640-690, y -24..24:
'#' only debuffed samples, '+' both, '.' only clean samples."""
import json, sys, collections
d = json.load(open(sys.argv[1]))
T0, T1 = float(sys.argv[2]) if len(sys.argv) > 2 else 168.6, float(sys.argv[3]) if len(sys.argv) > 3 else 190.0
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)
out = {}
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    iv = collections.defaultdict(list); open_ = {}
    for e in sorted(f["slick_debuffs"], key=lambda e: e["timestamp"]):
        k = (e["targetID"], e["sourceID"])
        if e["type"] == "applydebuff": open_[k] = T(e["timestamp"])
        elif e["type"] == "removedebuff" and k in open_: iv[e["targetID"]].append((open_.pop(k), T(e["timestamp"])))
    for k, s in open_.items(): iv[k[0]].append((s, 999))
    pts = []
    for e in f["dmg"]:
        if e.get("x") is None or e.get("resourceActor") != 2: continue
        t = T(e["timestamp"])
        if not (T0 <= t <= T1): continue
        x, y = P(e)
        ins = any(a - 0.05 <= t <= b + 0.05 for a, b in iv.get(e["targetID"], []))
        pts.append((t, x, y, ins, e["targetID"]))
    out[f"{f['code']}#{f['fight']}"] = pts
    g = collections.defaultdict(lambda: [0, 0])
    for t, x, y, ins, _ in pts: g[(int((x - 640) // 2), int((y + 24) // 2))][1 if ins else 0] += 1
    print(f"== {f['code']}#{f['fight']}  samples {len(pts)} debuffed {sum(p[3] for p in pts)}   (x 640..690 down, y -24..24 across)")
    for i in range(25):
        row = ""
        for j in range(24):
            c, s = g.get((i, j), (0, 0))
            row += "+" if c and s else "#" if s else "." if c else " "
        print(f"  {640 + 2 * i:4d} {row}")
json.dump(out, open(sys.argv[-1] if sys.argv[-1].endswith('.json') and len(sys.argv) > 4 else "/tmp/i1847b/labelled.json", "w"))
