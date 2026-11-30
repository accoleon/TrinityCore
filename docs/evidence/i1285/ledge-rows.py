#!/usr/bin/env python3
"""Item 1285 ledge case: per placed follower, its placement, approach / released / cross / unstick / fall rows, and the
first time after placement it stood within 30 yd (3D) of its tank (follower row position against the tank's row nearest
in time, within 3 s).  usage: ledge-rows.py <sqlite> <tank> <m1> <m2> <m3> <m4>"""
import bisect, json, sqlite3, sys, time

db, tank, mem = sys.argv[1], sys.argv[2], sys.argv[3:]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
g = {n: g for g, n in c.execute("SELECT guid, name FROM bot")}
since = int(time.time() * 1000) - 3 * 3600 * 1000
tp = c.execute("SELECT t, x, y, z FROM event WHERE guid=? AND t>=? AND x IS NOT NULL ORDER BY t", (g[tank], since)).fetchall()
tt = [r[0] for r in tp]
hm = lambda t: time.strftime("%H:%M:%S", time.localtime(t / 1000))
for m in mem:
    rows = c.execute("SELECT t, subsystem||'.'||feature||'.'||type, x, y, z, payload FROM event WHERE guid=? AND t>=? ORDER BY t",
                     (g[m], since)).fetchall()
    place = max((r[0] for r in rows if r[1] == "Travel.teleport.teleported" and json.loads(r[5]).get("source") == "place"), default=None)
    print(f"== {m} placed {hm(place) if place else '-'}")
    if not place:
        continue
    reached = None
    for t, k, x, y, z, p in rows:
        if t < place:
            continue
        d = json.loads(p)
        if (k in ("Travel.navlink.approach", "Travel.navlink.cross") and d.get("result") != "hop") or k == "Group.follow.unstick" \
                or ".fall" in k:
            f = {key: d[key] for key in ("link", "result", "why", "reason", "mode", "goal", "teleported", "anchor_yd", "to_mouth",
                                         "long_walk", "drop") if key in d}
            print(f"  {hm(t)} {k} ({x:.1f}, {y:.1f}, {z:.1f}) {json.dumps(f)}")
        if reached is None and x is not None and t > place + 3000 and tt:
            i = bisect.bisect_left(tt, t)
            j = min((j for j in (i - 1, i) if 0 <= j < len(tt)), key=lambda j: abs(tt[j] - t))
            if abs(tt[j] - t) <= 3000 and ((x - tp[j][1]) ** 2 + (y - tp[j][2]) ** 2 + (z - tp[j][3]) ** 2) ** 0.5 <= 30:
                reached = t
    print(f"  within 30 yd of {tank}: {hm(reached) + f' (+{(reached - place) / 1000:.0f} s)' if reached else 'NO'}")
