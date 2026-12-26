"""When a gather's tank turned to each leg, when it stood, and how long it waited for a creature behind it. legs.py DB..."""
import json, sqlite3, sys
for f in sys.argv[1:]:
    d = sqlite3.connect(f"file:{f}?mode=ro", uri=True)
    rn = d.execute("select max(run_id) from keystone_run").fetchone()[0]
    build = d.execute("select build from run where run_id=?", (rn,)).fetchone()[0]
    for k, i, s in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440'", (rn,)).fetchall():
        o = {}
        for t, p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='chain' and t between ? and ? order by t", (rn, i, s, s + 62000)):
            x = json.loads(p)
            at = round((t - s) / 1000, 1)
            if x.get("result") == "trail_wait_end":
                o["trail_wait_s"] = round(o.get("trail_wait_s", 0) + x["wait_ms"] / 1000, 1)
            if x.get("result") == "target":
                o[f"leg{x.get('order')}"] = at
            if x.get("result") == "stand":
                o.setdefault("stand", at)
        print(build, "key", k, {a: o.get(a) for a in ("leg1", "leg3", "leg4", "leg5", "leg6", "stand", "trail_wait_s")})
