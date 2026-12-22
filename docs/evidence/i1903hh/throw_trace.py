"""throw_trace.py DB RUN: first pulls: at each Hearty Bellow a member's place just before the hit and 1.2 s after it, and whether a Bonespiked hit follows within 3 s;
the slam cone before it (tank's bearing from the slam spot as the slam lands) and each place's bearing off it."""
import collections, json, math, sqlite3, statistics as st, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); nm = dict(c.execute("select guid,name from bot"))
PILE, SLAM = (4263.7, -5218.5), (4246.5, -5240.9); seen = set(); rows = []; tanks = []
def off(a, b): return abs(math.degrees(math.remainder(a - b, 2 * math.pi)))
def bear(p, q): return math.atan2(q[1] - p[1], q[0] - p[0])
for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
    g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]; s = nm[g[0]][-2:]
    if s in seen: continue
    seen.add(s); pos = {x: c.execute("select t,x,y from event where run_id=? and guid=? and t between ? and ? and x is not null order by t", (run, x, o, z)).fetchall() for x in g}
    at = lambda x, t: min(pos[x], key=lambda r: abs(r[0] - t))[1:] if pos[x] else None
    tk = collections.defaultdict(list); b = []
    for x in g:
        for t, p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1235405,%')", (run, x, o, z)):
            d = json.loads(p); tk[x].append((t, d["spell"], d["kind"]))
    tank = next(x for x in g if nm[x].startswith("Viad"))
    for t in sorted(t for x in g for t, sp, k in tk[x] if sp == 1235125 and k == "spell"):
        if not b or t - b[-1] > 15000: b.append(t)
    for t in b:
        slam = t - 40100 + 8700 + 3000                          # the slam before this bellow has landed by then
        cone = bear(SLAM, at(tank, slam)); tanks.append(round(math.degrees(cone)))
        for x in g:
            if not any(abs(q - t) < 300 and sp == 1235125 for q, sp, k in tk[x]): continue
            a, z2 = at(x, t - 250), at(x, t + 1300); hits = [q - t for q, sp, k in tk[x] if sp == 1235405 and 0 <= q - t < 3000]
            pre = [q for q, sp, k in tk[x] if sp == 1235405 and -3000 <= q - t < 0]
            rows.append((nm[x][:4], math.dist(PILE, a), math.dist(a, z2), math.dist(SLAM, a), off(bear(SLAM, a), cone), math.dist(SLAM, z2), off(bear(SLAM, z2), cone), len(hits), hits[:1], len(pre), a, z2, s))
print("tank's bearing from the slam spot, degrees:", sorted(tanks))
for w in ("all", "Viad", "Kuko", "Tufl", "Tret", "Saed"):
    r = [q for q in rows if w in ("all", q[0])]; h = [q for q in r if q[7]]
    f = lambda v, i: round(st.median(q[i] for q in v), 1) if v else None
    print(w, "bellows", len(r), "with a Bonespiked hit after", len(h), "| from the boss", f(r, 1), "moved in 1.3 s", f(r, 2), "| in cone&range before", sum(q[4] <= 60 and q[3] <= 36 for q in r), "after", sum(q[6] <= 60 and q[5] <= 36 for q in r), "| hit: before in cone", sum(q[4] <= 60 and q[3] <= 36 for q in h), "after", sum(q[6] <= 60 and q[5] <= 36 for q in h), "moved", f(h, 2))
for q in [q for q in rows if q[7]][:14]: print(q[12], q[0], "boss yd %.1f moved %.1f | slam yd/off before %.0f/%.0f after %.0f/%.0f" % q[1:7], q[8], [round(v, 1) for v in q[10]], [round(v, 1) for v in q[11]])
