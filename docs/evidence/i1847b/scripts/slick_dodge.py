"""Retail raid finder fights: how far each player moves across the submerge (the position sample nearest each instant,
within 0.6 s): 157.0->161.5 s (the sets), 162.5->165.5 s (submerged, before the rings), 165.5->168.3 s (the rings shown,
before the venom lands), and how many stand in x 648-692, y -20..20 at each instant."""
import json, sys, math, collections, statistics as st
d = json.load(open(sys.argv[1]))
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)
inst = (157.0, 161.5, 162.5, 165.5, 168.3)
agg = collections.defaultdict(list)
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    track = collections.defaultdict(list)
    for e in f["dmg"]:
        if e.get("x") is not None and e.get("resourceActor") == 2: track[e["targetID"]].append((T(e["timestamp"]), *P(e)))
    def at(pid, t):
        c = min(track[pid], key=lambda s: abs(s[0] - t), default=None)
        return (c[1], c[2]) if c and abs(c[0] - t) <= 0.6 else None
    zone = lambda p: p and 648 <= p[0] <= 692 and -20 <= p[1] <= 20
    line = []
    for a, b in ((157.0, 161.5), (162.5, 165.5), (165.5, 168.3)):
        mv = [math.dist(at(p, a), at(p, b)) for p in track if at(p, a) and at(p, b)]
        rate = [m / (b - a) for m in mv]
        agg[(a, b)] += rate
        line.append(f"{a}->{b}: n {len(mv)} median {st.median(rate):.2f} yd/s" if mv else f"{a}->{b}: -")
    zc = [sum(1 for p in track if zone(at(p, t))) for t in inst]
    print(f"{f['code']}#{f['fight']}: " + "; ".join(line) + "; in zone at " + " ".join(f"{t}:{z}" for t, z in zip(inst, zc)))
for k, v in agg.items(): print(f"pooled {k[0]}->{k[1]}: n {len(v)} median {st.median(v):.2f} yd/s, moving > 1 yd/s: {sum(r > 1 for r in v)}")
