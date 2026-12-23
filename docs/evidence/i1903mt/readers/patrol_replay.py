"""patrol_replay.py PICKLES TREE: the order the gather's wait gives at each recorded opening of a pull, before and after the correction.
The patrols' places come from their waypoint paths (docs/evidence/i1903fu/patrols.tsv, 2.5 yd/s), their phase from the places the parties' rows name.
Flat ground, no line of sight: more meetings than the server sees."""
import sys, csv, math, bisect, collections as C
sys.path.insert(0, sys.argv[2] + "/docs/evidence/i1903mj/readers")
import mj
SPEED, AGGRO, SPREAD, TAIL, PACES = 2.5, 16.0, 8.0, 45.0, (8.0, 6.0, 4.0)
def paths(tree):
    P = C.defaultdict(list)
    for r in csv.DictReader(open(tree + "/docs/evidence/i1903fu/patrols.tsv"), delimiter="\t"):
        P[int(r["guid"])].append((int(r["NodeId"]), float(r["PositionX"]), float(r["PositionY"]), int(r["Delay"] or 0) / 1000))
    out = {}
    for s, n in P.items():
        n.sort(); T, t = [], 0.0
        for i, (_, x, y, d) in enumerate(n):
            T.append((t, x, y))
            if d: t += d; T.append((t, x, y))
            nx = n[(i + 1) % len(n)]; t += max(.1, math.hypot(nx[1] - x, nx[2] - y) / SPEED)
        T.append((t, n[0][1], n[0][2])); out[s] = T
    return out
def place(T, t):
    t %= T[-1][0]; i = max(1, bisect.bisect([p[0] for p in T], t)); i = min(i, len(T) - 1); a, b = T[i - 1], T[i]
    f = (t - a[0]) / (b[0] - a[0]) if b[0] > a[0] else 1.0
    return a[1] + f * (b[1] - a[1]), a[2] + f * (b[2] - a[2])
def seen(P, spawn, until):
    for e in P["ev"]:
        d = e[4]
        if e[0] >= until: return
        if d.get("on_way_spawn") == spawn and "on_way_x" in d: yield e[0], d["on_way_x"], d["on_way_y"]
        elif d.get("spawn_id") == spawn and e[3] == "route_skip": yield e[0], d["x"], d["y"]
def phase(P, spawn, T, until):
    O = list(seen(P, spawn, until))
    if not O: return None, None, 0
    best = min((sum(math.hypot(*(a - b for a, b in zip(place(T, t + k * .5), (x, y)))) for t, x, y in O) / len(O), k * .5) for k in range(int(T[-1][0] * 2)))
    return best[1], best[0], len(O)
def along(W, yd):
    for i in range(1, len(W)):
        l = math.hypot(W[i][0] - W[i - 1][0], W[i][1] - W[i - 1][1])
        if yd < l: return W[i - 1][0] + yd / l * (W[i][0] - W[i - 1][0]), W[i - 1][1] + yd / l * (W[i][1] - W[i - 1][1])
        yd -= l
    return W[-1]
def yards(W): return sum(math.hypot(W[i][0] - W[i - 1][0], W[i][1] - W[i - 1][1]) for i in range(1, len(W)))
def comes(W, lead, fight, T, ph, pace, tail=TAIL):
    """The second of the draw at which the patrol first meets the party, and where: a member on the way or the stand."""
    Y = yards(W); end = max(lead / pace + fight, Y / pace); s = 0.0
    while s <= end:
        x, y = place(T, ph + s); head = s * pace
        for k in range(5):
            at = head - tail * k / 4
            if 0 <= at <= Y and math.hypot(*(a - b for a, b in zip(along(W, at), (x, y)))) <= AGGRO: return s, "way"
        if head >= Y and math.hypot(W[-1][0] - x, W[-1][1] - y) <= AGGRO + SPREAD: return s, "stand"
        s += 1.0
    return None
def delay(W, lead, fight, tracks, most, here):
    """Seconds the party waits: -1 when none up to `most` avoids every patrol. `here`: the place it waits at is asked too."""
    for s in range(0, most + 1, 2):
        if here and any(math.hypot(*(a - b for a, b in zip(W[0], place(T, ph + q)))) <= AGGRO + SPREAD for T, ph in tracks for q in range(0, s)): return -1
        if not any(comes(W, lead, fight, T, ph + s, p) for T, ph in tracks for p in PACES): return s
    return -1
if __name__ == "__main__":
    TR = paths(sys.argv[2])
    W = [(4247.6, -5185.3), (4190.0, -5146.0), (4123.0, -5130.0), (4119.9, -5124.2)]
    T = TR[11000565]; lap = T[-1][0]
    print("lap", round(lap, 1), "yards", round(yards(W)))
    for fight in (0, 20, 45, 60):
        D = {m: [delay(W, 75, fight, [(T, ph)], m, False) for ph in range(0, int(lap), 2)] for m in (12, 20, 30, 45)}
        for m, d in D.items(): print("fight", fight, "most", m, "clear now", d.count(0), "a wait avoids", sum(x > 0 for x in d), "none", d.count(-1), "mean wait", round(sum(x for x in d if x > 0) / max(1, sum(x > 0 for x in d)), 1))
