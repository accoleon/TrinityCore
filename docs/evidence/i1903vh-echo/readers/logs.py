"""Spectral Slash and the Echoes in the logged Nalorakk fights: logs.py logs.pkl [detail]. Positions are yards of the map."""
import pickle, sys, math, bisect, collections as C, statistics as S
L = pickle.load(open(sys.argv[1], "rb")); detail = len(sys.argv) > 2
tot = C.Counter(); share = []; every = []; near_all = []; walk_all = []; reach_in = []; drops_all = 0
P = lambda e: (e["x"] / 100, e["y"] / 100)
def spec(p): return p[2] or p[1] if p else "?"
for rid, r in sorted(L.items(), key=lambda q: q[1]["lv"]):
    ev, act, pl = r["ev"], r["act"], r["pl"]
    mauls = sorted({e["timestamp"] for e in ev["Casts", "Enemies"] if e.get("abilityGameID") == 1242860 and e["type"] == "begincast"})
    if not mauls: print(rid, "+%d" % r["lv"], "no Nalorakk"); continue
    boss = {e["sourceID"] for e in ev["Casts", "Enemies"] if e.get("abilityGameID") == 1242860}
    # the last pull: Mauls with no gap over 90 s
    st = mauls[-1]
    for t in reversed(mauls):
        if st - t > 90000: break
        st = t
    z = st - 9000
    end = max(e["timestamp"] for e in ev["Casts", "Friendlies"]); T = lambda e: (e["timestamp"] - z) / 1000
    pos = C.defaultdict(list)
    for q in (("Casts", "Friendlies"), ("DamageTaken", "Friendlies"), ("Healing", "Friendlies")):
        for e in ev[q]:
            if "x" not in e: continue
            w = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID")
            if w in pl: pos[w].append((T(e), *P(e)))
    for v in pos.values(): v.sort()
    def at(w, t, tol=1.5):
        v = pos[w]; i = bisect.bisect(v, (t,)); c = [x for x in v[max(0, i - 1):i + 1] if abs(x[0] - t) <= tol]
        return min(c, key=lambda x: abs(x[0] - t))[1:] if c else None
    echo = {}
    for e in ev["Debuffs", "Friendlies"]:
        if e.get("abilityGameID") == 1242869 and e["type"] == "removedebuff" and T(e) > 0:
            p = at(e["targetID"], T(e))
            if p: echo[len(echo)] = (T(e), *p, e["targetID"])
    drops_all += len(echo); near = []
    D = list(echo.values())
    for i, a in enumerate(D):
        b = [math.dist(a[1:3], q[1:3]) for q in D if q is not a and -95 < q[0] - a[0] <= .5]
        if b: near.append(min(b))
    near_all += near
    app = [e for e in ev["Debuffs", "Friendlies"] if e.get("abilityGameID") == 1255577 and e["type"] in ("applydebuff", "applydebuffstack") and T(e) > 0]
    hit = [e for e in ev["DamageTaken", "Friendlies"] if e.get("abilityGameID") == 1255577 and T(e) > 0]
    # drops the bearer still stands on 2.1 s later, and the least distance of any member to a standing Echo over time
    n = 0
    for a in D:
        q = at(a[3], a[0] + 2.1, .6)
        if q: walk_all.append(math.dist(q, a[1:3]))
    tot["fights"] += 1; tot["s"] += (end - z) / 1000; tot["applied"] += len(app); tot["ticks"] += len(hit); tot["withtouch"] += bool(app)
    dth = [(round(T(e)), spec(pl.get(e["targetID"]))) for e in ev["Deaths", "Friendlies"] if e.get("targetID") in pl and T(e) > 0]
    print(rid, "+%d" % r["lv"], "%.0f s" % ((end - z) / 1000), "drops", len(D), "nearest Echo to a drop, least/median %.1f/%.1f" % (min(near or [0]), S.median(near or [0])), "touches", len(app), "ticks", len(hit), "deaths", dth)
    for e in app:
        w = e["targetID"]; t = T(e); p = at(w, t, 1.0); hs = [h for h in hit if h["targetID"] == w and -.2 <= T(h) - t < 13]
        dd = sorted((round(math.dist(p, q[1:3]), 1), round(t - q[0], 1), "own" if q[3] == w else "") for q in D if p and 0 <= t - q[0] < 130)[:3]
        mp = [h for h in hs if h.get("maxHitPoints")]
        print("     %6.1f %-12s stack %s | Echoes (yd, age) %s | ticks at %s of max health %s raw %s" % (t, spec(pl.get(w)), e.get("stack", 1), dd, [round(T(h) - t, 2) for h in hs],
              [round(100 * (h.get("amount", 0) + h.get("absorbed", 0)) / h["maxHitPoints"]) for h in mp], [h.get("unmitigatedAmount") for h in hs]))
print(dict(tot), "drops", drops_all)
if near_all:
    q = sorted(near_all); print("nearest other Echo to a drop: p10 %.1f median %.1f p90 %.1f, under 10 yd %d of %d" % (q[len(q) // 10], S.median(q), q[9 * len(q) // 10], sum(x < 10 for x in q), len(q)))
    q = sorted(walk_all); print("bearer 2.1 s after its drop, yd off: p10 %.1f median %.1f, under 3 yd %d of %d" % (q[len(q) // 10], S.median(q), sum(x < 3 for x in q), len(q)))
    print("touches a member and minute %.3f" % (tot["applied"] / (tot["s"] / 60 * 5)))
