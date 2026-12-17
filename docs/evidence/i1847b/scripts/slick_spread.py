"""Pooled over the raid finder fights: the points known inside each twin's Noxious Slick (ticks; applications with a
position sample within 0.25 s), split by the twin's side (its cast positions: y < 0 Vexhul's side, y > 0 Ithraz's), and
their spread: mean, standard deviation, bearing and distance from the platform centre (605, 2)."""
import json, sys, math, collections, statistics as st
d = json.load(open(sys.argv[1]))
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)
side_pts = collections.defaultdict(list)
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    twin = {}
    for e in f["enemy_casts"]:
        if e.get("x") is not None and e.get("resourceActor") == 1: twin.setdefault(e["sourceID"], P(e))
    track = collections.defaultdict(list)
    for e in f["dmg"]:
        if e.get("x") is None or e.get("resourceActor") != 2: continue
        track[e["targetID"]].append((T(e["timestamp"]), *P(e)))
    apps = [e for e in f["slick_debuffs"] if e["type"] == "applydebuff"]
    for src in {e["sourceID"] for e in apps}:
        if src not in twin: print("no twin pos", f["code"], src); continue
        side = "y-" if twin[src][1] < 0 else "y+"
        ins = [P(e) for e in f["dmg"] if e.get("abilityGameID") == 1309471 and e.get("sourceID") == src and e.get("x") is not None]
        for e in apps:
            if e["sourceID"] != src: continue
            t = T(e["timestamp"]); c = min(track.get(e["targetID"], []), key=lambda s: abs(s[0] - t), default=None)
            if c and abs(c[0] - t) <= 0.25: ins.append((c[1], c[2]))
        side_pts[side] += [(f["code"], p) for p in set(ins)]
        print(f"{f['code']}#{f['fight']} src {src} twin at ({twin[src][0]:.1f}, {twin[src][1]:.1f}) side {side} distinct inside points {len(set(ins))}")
for side, pts in side_pts.items():
    xs = [p[0] for _, p in pts]; ys = [p[1] for _, p in pts]
    br = [math.atan2(p[1] - 2, p[0] - 605) for _, p in pts]; ds = [math.dist(p, (605, 2)) for _, p in pts]
    print(f"{side}: n {len(pts)} x {min(xs):.0f}..{max(xs):.0f} mean {st.mean(xs):.1f} sd {st.pstdev(xs):.1f}; y {min(ys):.0f}..{max(ys):.0f} mean {st.mean(ys):.1f} sd {st.pstdev(ys):.1f}; "
          f"bearing mean {st.mean(br):.2f} sd {st.pstdev(br):.2f}; dist from centre {min(ds):.0f}..{max(ds):.0f} mean {st.mean(ds):.1f}")
