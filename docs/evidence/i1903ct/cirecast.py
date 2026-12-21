"""Celestial Infusion 1241059 casts (rotation cast_verified rows) by our Brewmasters from the first stand -3 s to +29 s, and
how many landed while the tank's own shield from an earlier cast was still up (tracked-aura rows): those replace the shield.
usage: cirecast.py DB RUN [--skip SFX,...]"""
import sqlite3, json, sys
db, run = sys.argv[1], int(sys.argv[2])
skip = set(sys.argv[4].split(',')) if len(sys.argv) > 4 and sys.argv[3] == '--skip' else set()
c = sqlite3.connect(db)
casts = over = 0
for g, name in c.execute("select guid,name from bot where class=10").fetchall():
    if name[-2:] in skip:
        continue
    st = c.execute("select min(t) from event where guid=? and run_id=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (g, run)).fetchone()[0]
    if not st:
        continue
    up = False
    for t, f, p in c.execute("select t,feature,payload from event where guid=? and run_id=? and t between ? and ? and ((feature='metrics' and type='aura' and json_extract(payload,'$.spell')=1241059) or (feature='rotation' and type='cast_verified' and json_extract(payload,'$.spell')=1241059)) order by t", (g, run, st - 20000, st + 29000)):
        d = json.loads(p)
        if f == 'metrics':
            up = d['what'] == 'apply'
            applied_at = t
        elif t >= st - 3000:
            casts += 1
            if up and t - applied_at > 1000:
                over += 1
print(f"casts {casts}, cast over the tank's own standing shield {over}")
