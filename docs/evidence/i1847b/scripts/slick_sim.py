"""Retail players at Noxious Slick's forming (each player's position sample nearest the fight's first application, within
0.5 s) against the script's placement: per twin, K impacts at RandomFloorPoint(centre, 0, spread) (uniform bearing,
uniform distance) on the platform triangle, each a disc of radius r. Prints the expected players struck at the forming
per fight (mean of 400 layouts) for each (K, r) beside retail's count (applications within 0.5 s of the first)."""
import json, sys, math, random, collections
d = json.load(open(sys.argv[1]))
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)
C = (605.0, 2.0)
tip = (C[0] + 84 * math.cos(0.0), C[1] + 84 * math.sin(0.0))
c1 = (C[0] + 72 * math.cos(2.04), C[1] + 72 * math.sin(2.04)); c2 = (C[0] + 75 * math.cos(4.28), C[1] + 75 * math.sin(4.28))
def side(a, b, p): return (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
def on_platform(p): return side(tip, c1, p) >= 0 and side(c1, c2, p) >= 0 and side(c2, tip, p) >= 0
fights = []
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    apps = [e for e in f["slick_debuffs"] if e["type"] == "applydebuff"]
    first = min(T(e["timestamp"]) for e in apps)
    hit = {e["targetID"] for e in apps if T(e["timestamp"]) <= first + 0.5}
    best = {}
    for e in f["dmg"]:
        if e.get("x") is None or e.get("resourceActor") != 2: continue
        t = T(e["timestamp"])
        if abs(t - first) <= 0.5 and (e["targetID"] not in best or abs(t - first) < best[e["targetID"]][0]): best[e["targetID"]] = (abs(t - first), P(e))
    pos = [p for _, p in best.values()]
    zone = [p for p in pos if 648 <= p[0] <= 692 and -20 <= p[1] <= 20]
    fights.append((f"{f['code']}#{f['fight']}", pos, len(hit), len(zone), len(hit & set(best))))
print("retail at the forming: fight, players with a sample within 0.5 s, of them in x 648-692 y -20..20, struck (all / with a sample)")
for n, pos, h, z, hs in fights: print(f"  {n}: {len(pos)} sampled, {z} in the zone, struck {h} ({hs} sampled)")
tot_h = sum(f[2] for f in fights); tot_z = sum(f[3] for f in fights); tot_s = sum(len(f[1]) for f in fights)
print(f"retail total: struck {tot_h} of {tot_s} sampled ({tot_z} in the zone)")
centres = [((605 + 66 * math.cos(-0.207)), 2 + 66 * math.sin(-0.207)), ((605 + 66 * math.cos(0.162)), 2 + 66 * math.sin(0.162))]
if len(sys.argv) > 2: centres = [tuple(map(float, c.split(","))) for c in sys.argv[2].split(";")]
spread = float(sys.argv[3]) if len(sys.argv) > 3 else 20.0
random.seed(1)
def layout(K):
    pts = []
    for c in centres:
        n = 0; a = 0
        while n < K and a < K * 6:
            a += 1; ang = random.uniform(0, 2 * math.pi); r = random.uniform(0, spread)
            p = (c[0] + r * math.cos(ang), c[1] + r * math.sin(ang))
            if on_platform(p): pts.append(p); n += 1
    return pts
print(f"centres {centres} spread {spread}")
print("K\\r " + " ".join(f"{r:6.1f}" for r in (2, 2.5, 3, 3.5, 4, 5, 6)))
for K in (1, 2, 3, 4, 6, 8):
    row = []
    for r in (2, 2.5, 3, 3.5, 4, 5, 6):
        s = 0
        for _ in range(400):
            L = layout(K)
            for n, pos, h, z, hs in fights: s += sum(any(math.dist(p, q) <= r for q in L) for p in pos)
        row.append(s / 400)
    print(f"{K:3d} " + " ".join(f"{v:6.1f}" for v in row))
