"""logs.py [RUN_ID...]: the logs' side of reach.py. Per stored run, from the first pull to the last boss's end: seconds in which the party has a creature in
the fight and a living member (hit or hitting within 5 s) is beyond 40 yd of the living healer (2-D, positions no older than 2.5 s), the tank's distance to the
healer, and each span of 3 s and longer with both ends' places. No sight in the logs."""
import sys, math, bisect, collections, statistics, importlib.machinery, importlib.util, json, os
sys.dont_write_bytecode = True
ROOT = "/home/accoleon/wowmidnight/tools/mplus-compare"
sys.path.insert(0, ROOT)
ld = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/mplus-compare"); sp = importlib.util.spec_from_loader("mplus_compare", ld)
MC = importlib.util.module_from_spec(sp); sys.modules["mplus_compare"] = MC; ld.exec_module(MC)
REACH, FIGHT_S = 40.0, 5.0
cache = MC.WclCache(MC.runtime_root() / "cache" / "warcraftlogs")
def at(track, ts, t, tol=2.5):
    i = bisect.bisect_left(ts, t); best = None
    for j in (i - 1, i):
        if 0 <= j < len(ts) and abs(ts[j] - t) <= tol and (best is None or abs(ts[j] - t) < abs(best[0] - t)): best = track[j]
    return best
def read(run):
    r = MC.resolve_ref(run, cache); pl = r.players(); pos = r.positions(); own = r.owner()
    act = collections.defaultdict(list)
    for e in r.events("DamageDone", "Friendlies"):
        g = own.get(e.get("sourceID"), e.get("sourceID"))
        if g in pl and e.get("targetID") not in pl: act[g].append(r.fs(e["timestamp"]))
    for e in r.events("DamageTaken", "Friendlies"):
        if e.get("targetID") in pl and e.get("sourceID") not in pl and e.get("sourceID", -1) > 0: act[e["targetID"]].append(r.fs(e["timestamp"]))
    for v in act.values(): v.sort()
    healer, tank = r.by_role("healer")[0], r.by_role("tank")[0]
    return r, pl, {g: pos.get(f"{g}.0", []) for g in pl}, act, healer, tank
def fights(act, g, t):
    v = act[g]; i = bisect.bisect_left(v, t - FIGHT_S)
    return i < len(v) and v[i] <= t + FIGHT_S
def main(run, spans):
    r, pl, tr, act, healer, tank = read(run)
    ts = {g: [p[0] for p in v] for g, v in tr.items()}
    first = min(v[0] for v in act.values()); last = max(v[-1] for v in act.values())
    secs, tot, known, sp, cur = collections.Counter(), 0, 0, [], {}
    ht = []
    for t in range(int(first), int(last)):
        h = at(tr[healer], ts[healer], t)
        for g in pl:
            if g == healer or not fights(act, g, t): continue
            tot += 1
            a = at(tr[g], ts[g], t)
            if not a or not h: continue
            known += 1; d = math.dist(a[1:3], h[1:3])
            if g == tank: ht.append(d)
            if d > REACH:
                secs[g] += 1; c = cur.get(g)
                if c and t - c[2] <= 2: c[2] = t; c[3] = max(c[3], d); c[4] = min(c[4], 100 * a[4] / max(1, a[5]))
                else: cur[g] = c = [g, t, t, d, 100 * a[4] / max(1, a[5]), a[1:3], h[1:3]]; sp.append(c)
    ht.sort()
    q = lambda f: ht[int(f * (len(ht) - 1))] if ht else -1
    print(f"== {run} +{r.record.get('mythic_level')} healer {pl[healer]['spec']} tank {pl[tank]['spec']}: beyond {sum(secs.values())} s of {known} known member seconds ({known}/{tot}) | "
          + ", ".join(f"{pl[g]['spec'].split('-')[-1]} {secs[g]}" for g in pl if g != healer) + f" | spans of 3 s {sum(1 for s in sp if s[2]-s[1]>=2)}"
          f" | healer-tank median {q(.5):.0f} p90 {q(.9):.0f} p99 {q(.99):.0f} max {q(1):.0f}")
    if spans:
        for g, b, e, d, hp, a, h in sorted(sp, key=lambda s: s[1]):
            if e - b >= 2:
                m = at(tr[tank], ts[tank], b, 5)
                print(f"  {b:5d}-{e:4d} {pl[g]['spec']:22s} max {d:3.0f} yd hp>={hp:3.0f} | h-tank {math.dist(h, m[1:3]) if m else -1:3.0f} m-tank {math.dist(a, m[1:3]) if m else -1:3.0f}")
    return sum(secs.values()), known, sum(1 for s in sp if s[2]-s[1]>=2)
if __name__ == "__main__":
    ids = [a for a in sys.argv[1:] if a.isdigit()] or sorted(p[:-5] for p in os.listdir("/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk") if p.endswith(".json") and p[:-5].isdigit())
    out = []
    for i in ids:
        try: out.append(main(i, "--spans" in sys.argv))
        except (Exception, SystemExit) as e: print(f"== {i}: not read: {type(e).__name__} {str(e)[:120]}")
    print("runs", len(out), "median beyond s", statistics.median(x[0] for x in out), "min", min(x[0] for x in out), "max", max(x[0] for x in out))
