"""Per raid finder fight and twin (the debuff's source): the points known inside that twin's Noxious Slick (every slick tick
from it: the victim's position at the tick; each application whose nearest position sample is within 0.25 s) and the
smallest circle round them; then how many clean samples (a player with no Noxious Slick at a damage event 0.5 s or more
after the first application) fall within that circle and within its radius + 2 yd."""
import json, sys, math, collections, itertools, random
d = json.load(open(sys.argv[1]))
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)
def mec(pts):
    # Welzl-free brute force: candidate circles from pairs and triples
    best = None
    def ok(c, r): return all(math.dist(c, p) <= r + 1e-6 for p in pts)
    if len(pts) == 1: return pts[0], 0.0
    for a, b in itertools.combinations(pts, 2):
        c = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); r = math.dist(a, b) / 2
        if (best is None or r < best[1]) and ok(c, r): best = (c, r)
    for a, b, cc in itertools.combinations(pts, 3):
        ax, ay = a; bx, by = b; cx, cy = cc
        dd = 2 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by))
        if abs(dd) < 1e-9: continue
        ux = ((ax*ax+ay*ay)*(by-cy)+(bx*bx+by*by)*(cy-ay)+(cx*cx+cy*cy)*(ay-by))/dd
        uy = ((ax*ax+ay*ay)*(cx-bx)+(bx*bx+by*by)*(ax-cx)+(cx*cx+cy*cy)*(bx-ax))/dd
        r = math.dist((ux, uy), a)
        if (best is None or r < best[1]) and ok((ux, uy), r): best = ((ux, uy), r)
    return best
summary = []
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    track = collections.defaultdict(list)
    for e in f["dmg"]:
        if e.get("x") is None or e.get("resourceActor") != 2: continue
        track[e["targetID"]].append((T(e["timestamp"]), *P(e), e.get("abilityGameID")))
    iv = collections.defaultdict(list); open_ = {}
    for e in sorted(f["slick_debuffs"], key=lambda e: e["timestamp"]):
        k = (e["targetID"], e["sourceID"])
        if e["type"] == "applydebuff": open_[k] = T(e["timestamp"])
        elif e["type"] == "removedebuff" and k in open_: iv[e["targetID"]].append((open_.pop(k), T(e["timestamp"])))
    for k, s in open_.items(): iv[k[0]].append((s, 999))
    apps = [e for e in f["slick_debuffs"] if e["type"] == "applydebuff"]
    first = min(T(e["timestamp"]) for e in apps)
    clean = [(x, y) for pid, tr in track.items() for (t, x, y, ab) in tr
             if first + 0.5 <= t <= 190 and not any(a - 0.3 <= t <= b + 0.3 for a, b in iv.get(pid, []))]
    name = f"{f['code']}#{f['fight']}"
    for src in sorted({e["sourceID"] for e in apps}):
        ins = [(P(e)) for e in f["dmg"] if e.get("abilityGameID") == 1309471 and e.get("sourceID") == src and e.get("x") is not None]
        for e in apps:
            if e["sourceID"] != src: continue
            t = T(e["timestamp"])
            c = min(track.get(e["targetID"], []), key=lambda s: abs(s[0] - t), default=None)
            if c and abs(c[0] - t) <= 0.25: ins.append((c[1], c[2]))
        if not ins: print(f"{name} src {src}: no exact inside point"); continue
        c, r = mec(ins)
        n0 = sum(math.dist(c, p) <= r for p in clean); n2 = sum(math.dist(c, p) <= r + 2 for p in clean)
        print(f"{name} src {src}: {len(ins):2d} inside points, smallest circle ({c[0]:.1f}, {c[1]:.1f}) r {r:.1f}; clean samples inside it {n0}, within r+2 {n2}; points " +
              " ".join(f"({x:.0f},{y:.0f})" for x, y in ins))
        summary.append(r)
print("radii:", sorted(round(r, 1) for r in summary))
