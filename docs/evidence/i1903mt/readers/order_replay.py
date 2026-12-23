"""order_replay.py PICKLES TREE: every recorded opening (chain stand_plan or pulling row) with a Spirit's walk known: the order of the wait before the correction
(asked once, 12 s at most) and after it (45 s at most, the waiting place asked, asked again until the first draw), then the same over every place of the walk."""
import sys, math, collections as C
from patrol_replay import *
sys.path.insert(0, sys.argv[2] + "/docs/evidence/i1903mj/readers")
import mj
TR = paths(sys.argv[2]); PACE = 8.4
def walk(way, lead, fight, tracks, new):
    """The seconds waited and the meeting that is left at the pace the tanks walk, None for none."""
    most = 45 if new else 12
    waited = 0.0; t = 0.0; yd = 0.0; Y = yards(way); first = None
    if not new:
        s = delay(way, lead, fight, tracks, most, False); waited = max(0, s); t = waited
        return waited, s, [m for T, ph in tracks for m in [comes(way, lead, fight, T, ph + t, PACE)] if m]
    while yd < lead:
        rest = [along(way, yd)] + [w for i, w in enumerate(way) if yards(way[:i + 1]) > yd]
        s = delay(rest, max(0, lead - yd), fight, [(T, ph + t) for T, ph in tracks], int(most - waited), True)
        if first is None: first = s
        if s > 0: waited += 1; t += 1; continue
        yd += PACE; t += 1
    met = []
    for T, ph in tracks:   # the walk as it went: the last part unbroken, as the order leaves it
        m = comes(way, lead, fight, T, ph + waited, PACE)
        if m: met.append(m)
    return waited, first, met
if __name__ == "__main__":
    spawns = C.defaultdict(C.Counter)
    for P in mj.load(sys.argv[1]):
        for e in P["ev"]:
            d = e[4]
            if e[2] == "pull" and e[3] == "engaged" and d.get("spawn_id"): spawns[d["spawn_id"]][(round(d["x"], 1), round(d["y"], 1))] += 1
    at = {s: c.most_common(1)[0][0] for s, c in spawns.items()}
    rows, courses = [], []
    for P in mj.load(sys.argv[1]):
        pull = None
        for e in P["ev"]:
            d = e[4]
            if e[2] != "pull": continue
            if e[3] == "pull" and d.get("result") == "pulling" and d.get("picker") != "engaged": pull = (e, [int(x) for x in d.get("pack_spawns", "").split(",") if x])
            if not (e[3] == "chain" and d.get("result") == "stand_plan" and pull and e[5]): continue
            pack = [at[s] for s in pull[1] if s in at and s not in TR]; here = (e[5], e[6])
            if not pack: continue
            way, left = [here], list(pack)
            while left: left.sort(key=lambda p: math.hypot(p[0] - way[-1][0], p[1] - way[-1][1])); way.append(left.pop(0))
            lead = yards(way[:2]); way.append((d["fight_x"], d["fight_y"]))
            engaged = {x[4]["spawn_id"] for x in P["ev"] if x[2] == "pull" and x[3] == "engaged" and x[0] < e[0]}
            tr = {s: phase(P, s, TR[s], e[0]) for s in (11000504, 11000565) if s not in pull[1] and s not in engaged}
            tr = {s: v for s, v in tr.items() if v[0] is not None and v[1] < 8 and min(math.hypot(a[0] - b[1], a[1] - b[2]) for a in way for b in TR[s]) < 45}
            if not tr: continue
            tracks = [(TR[s], v[0] + e[0]) for s, v in tr.items()]
            joined = [(x[4]["spawn_id"], round(x[0] - e[0])) for x in P["ev"] if x[2] == "pull" and x[3] == "engaged" and x[4].get("spawn_id") in tr and e[0] <= x[0] <= e[0] + 60]
            old, new = walk(way, lead, 45, tracks, False), walk(way, lead, 45, tracks, True)
            f = lambda m: ";".join(f"{a:.0f}s {b}" for a, b in m) or "-"
            print(P["s"], P["lv"], round(e[0]), "patrols", ",".join(map(str, tr)), "yards", round(yards(way)), "| before: wait", old[0], "order", old[1], "meets", f(old[2]), "| after: wait", round(new[0]), "order", new[1], "meets", f(new[2]), "| recorded", joined or "-")
            courses.append((way, lead, list(tr)))
    for name, new in (("before", False), ("after", True)):
        n = met = 0; wait = 0.0; wh = C.Counter()
        for way, lead, S in courses:
            for s in S:
                T = TR[s]
                for ph in range(0, int(T[-1][0]), 6):
                    w = walk(way, lead, 45, [(T, ph)], new); n += 1; wait += w[0]; met += bool(w[2]); wh[w[2][0][1] if w[2] else "none"] += 1
        print("every place of the walk,", name, ": openings", n, "met", met, f"{100 * met / max(1, n):.0f}%", "mean wait", round(wait / max(1, n), 1), dict(wh))
