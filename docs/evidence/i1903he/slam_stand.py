"""slam_stand.py DB RUN..: healer at Bonespike Slam (cast begin taken as bellow hit + 8.7 s, boss at the slam spot): distance as the cast begins and lands, slam hits on members, Bonespiked and Toxic Spores damage on the healer a minute, its movement spells."""
import collections, json, math, sqlite3, statistics as st, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); nm = dict(c.execute("select guid,name from bot")); SPOT = (4246.5, -5240.9)
for run in map(int, sys.argv[2:]):
    seen = set(); begin, land = [], []; hits = collections.Counter(); taken = collections.Counter(); moves = collections.Counter(); secs = 0; whole = []
    for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
        g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]
        if nm[g[0]][-2:] in seen: continue
        seen.add(nm[g[0]][-2:]); q = ",".join(map(str, g)); k = next(x for x in g if nm[x].startswith("Kuko")); b = []
        dead = c.execute("select min(t) from event where run_id=? and guid=? and type='died' and t>?", (run, k, o + 1000)).fetchone()[0] or z
        for t, x, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='damage' and type='taken' order by t", (run, o, z)):
            d = json.loads(p); s = d.get("spell")
            if s in (1235125, 1234681) and (not b or t - b[-1] > 15000): b.append(t)
            if s == 1235129: hits[nm[x][:5]] += 1
            if x == k and s in (1235405, 1234846): taken[s] += d.get("amount") or d.get("damage") or 0
        rows = c.execute("select t,x,y,payload from event where run_id=? and guid=? and t between ? and ? and x is not null order by t", (run, k, o, min(dead, z))).fetchall()
        secs += (min(dead, z) - o) / 1000
        for t, x, y, p in rows:
            d = json.loads(p)
            if d.get("spell") in (2645, 58875, 192063) : moves[d["spell"]] += 1
        for t in b:
            for at, out in ((t + 8700, begin), (t + 12700, land)):
                near = [r for r in rows if abs(r[0] - at) < 1200]
                if near: r = min(near, key=lambda r: abs(r[0] - at)); out.append(math.dist(r[1:3], SPOT))
    f = lambda v: f"n {len(v)}, median {st.median(v):.1f}, upper quartile {sorted(v)[3*len(v)//4]:.1f}, over 20 yd {sum(i > 20 for i in v)}"
    print(f"run {run}: cast begins: {f(begin)}; lands: {f(land)}; slam hits {dict(hits)}; healer a minute: Bonespiked {taken[1235405]/secs*60/1000:.0f}k, Toxic Spores {taken[1234846]/secs*60/1000:.0f}k; movement spell rows {dict(moves)}")
