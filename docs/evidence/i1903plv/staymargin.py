"""staymargin.py DB...: the members that stayed in Pulverize's area for a prison: seconds before the strike at which they set off and crossed 12 yd."""
import sqlite3, sys, json, math, statistics as st
for db in sys.argv[1:]:
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); casts = [(json.loads(p)["instance_id"], t) for t, p in c.execute("select t,payload from event_row where type='enemy_cast' and payload like '%1240280%'")]
    begin = [(j["instance_id"], t, j["caster_x"], j["caster_y"]) for t, j in ((t, json.loads(p)) for t, p in c.execute("select t,payload from event_row where type='enemy_cast_begin' and payload like '%1240280%'"))]
    left, cross, late = [], [], 0
    unit = {i: e for i, e in c.execute("select id,entry from unit")}
    tombs = [(i, b, e or b, x, y, u) for u, i, b, e, x, y in c.execute("select unit,instance_id,begin_ms,end_ms,begin_x,begin_y from creature_combat") if unit.get(u) == 246591]
    keys = {i: (n, m) for n, (i, m) in enumerate(c.execute("select instance_id, max(started_ms) from keystone_run group by 1 order by 1"))}
    names = dict(c.execute("select guid, substr(name,1,8)||'/'||spec from keystone_member"))
    for t, g, inst, p in c.execute("select t,guid,instance_id,payload from event_row where type='hazard' and payload like '%\"ground\"%' and payload like '%1240280%'").fetchall():
        l = next((x for i, x in casts if i == inst and t <= x < t + 4200), None); b = next(((x, y) for i, s, x, y in begin if i == inst and l and abs(l - s - 4000) < 400), None)
        if not l or not b or json.loads(p).get("rooted"): continue
        if not c.execute("select 1 from event_row where guid=? and type='hazard' and t between ? and ? and payload like '%stay_for_prison%'", (g, t - 4000, t)).fetchone(): continue
        pts = [(q, math.hypot(x / 100 - b[0], y / 100 - b[1])) for q, x, y in c.execute("select t,x,y from member_sample where guid=? and t between ? and ? order by t", (g, t - 600, l + 600))]
        me = min(pts, key=lambda q: abs(q[0] - t), default=None); at = c.execute("select x,y from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1", (g, t - 900, t + 900, t)).fetchone()
        stand = sorted((round(math.hypot(at[0]/100 - x, at[1]/100 - y), 1), round((e - t) / 1000, 1)) for i, b0, e, x, y, u in tombs if i == inst and b0 < t < e - 60) if at else []
        if not stand: continue
        print(f"  {db[-10:-7]} {chr(97+keys[inst][0])} {(t-keys[inst][1])/1000:.1f} {names.get(g)} left {(l-t)/1000:.2f} s before, {me[1] if me else -1:.1f} yd from the centre, path {json.loads(p).get('path_yd', -1):.1f}; others' tombs (yd, stands s more): {stand}")
        out = None
        for (t1, d1), (t2, d2) in zip(pts, pts[1:]):
            if d1 <= 12 < d2: out = t1 + (t2 - t1) * (12 - d1) / (d2 - d1); break
        left.append((l - t) / 1000)
        if out: cross.append((l - out) / 1000)
    q = lambda v: " ".join(f"{sorted(v)[int(p*(len(v)-1))]:.2f}" for p in (0, .1, .25, .5, .75, .9, 1))
    print(db[-10:], "left before the strike n", len(left), q(left), "| crossed 12 yd before it n", len(cross), q(cross))
