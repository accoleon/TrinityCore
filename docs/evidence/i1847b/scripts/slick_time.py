"""Pooled: the inside points (ticks; applications with a sample within 0.25 s) of each twin's Noxious Slick by time after
the fight's first application, with their spread round the twin side's mean point."""
import json, sys, math, collections, statistics as st
d = json.load(open(sys.argv[1]))
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)
rows = []
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    track = collections.defaultdict(list)
    for e in f["dmg"]:
        if e.get("x") is not None and e.get("resourceActor") == 2: track[e["targetID"]].append((T(e["timestamp"]), *P(e)))
    apps = [e for e in f["slick_debuffs"] if e["type"] == "applydebuff"]; first = min(T(e["timestamp"]) for e in apps)
    for e in f["dmg"]:
        if e.get("abilityGameID") == 1309471 and e.get("x") is not None: rows.append((T(e["timestamp"]) - first, P(e), "tick"))
    for e in apps:
        t = T(e["timestamp"]); c = min(track.get(e["targetID"], []), key=lambda s: abs(s[0] - t), default=None)
        if c and abs(c[0] - t) <= 0.25: rows.append((t - first, (c[1], c[2]), "apply"))
for lo, hi in ((0, 1), (1, 3), (3, 6), (6, 10), (10, 25)):
    sel = [p for t, p, k in rows if lo <= t < hi]
    if not sel: continue
    m = (st.mean(p[0] for p in sel), st.mean(p[1] for p in sel))
    print(f"{lo:2d}-{hi:2d} s after forming: n {len(sel):3d} mean ({m[0]:.1f}, {m[1]:.1f}) x {min(p[0] for p in sel):.0f}..{max(p[0] for p in sel):.0f} y {min(p[1] for p in sel):.0f}..{max(p[1] for p in sel):.0f} mean dist from (663, 2) {st.mean(math.dist(p, (663, 2)) for p in sel):.1f}")
