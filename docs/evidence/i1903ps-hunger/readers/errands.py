"""Offering errands given while the second gather is drawn, by their distance from the tank: errands.py ARCHIVE.sqlite..."""
import sqlite3, json, sys, collections as C
for p in sys.argv[1:]:
    d = sqlite3.connect(f'file:{p}?mode=ro', uri=True); d.text_factory = lambda b: b.decode('utf8', 'replace')
    for k, rn, i, s0 in d.execute("select id,run_id,instance_id,started_ms from keystone_run where route like '%23351536' and run_id=(select max(run_id) from keystone_run)").fetchall():
        M = dict(d.execute('select guid,spec from keystone_member where keystone_run=?', (k,)))
        tank = [g for g, s in M.items() if s == 104][0]
        a = d.execute("select t from event_row where run_id=? and instance_id=? and type='walk_plan' and payload like '%planned%' and t>? order by t limit 1", (rn, i, s0 + 60000)).fetchone()[0]
        out, seen = [], {}
        for t, g, ty, q in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and payload like '%11000458%' and t between ? and ? order by t", (rn, i, a - 5000, a + 45000)):
            if t - seen.get(g, 0) > 15000:
                xy = d.execute('select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1', (rn, tank, t)).fetchone()
                out.append((round((t - s0) / 1000), M.get(g), ty, 'tank to pool yd', round(((xy[0] / 100 - 4219) ** 2 + (xy[1] / 100 + 5088) ** 2) ** .5)))
            seen[g] = t
        far = C.Counter()
        for g, s in M.items():
            for t, x, y, tx, ty_ in d.execute('select a.t,a.x,a.y,b.x,b.y from member_sample a join member_sample b on b.run_id=a.run_id and b.guid=? and b.t=a.t where a.run_id=? and a.guid=? and a.t between ? and ?', (tank, rn, g, a, a + 40000)):
                far[s] = max(far[s], round(((x - tx) ** 2 + (y - ty_) ** 2) ** .5 / 100))
        print(p.split('/')[-1], k, 'draw from', round((a - s0) / 1000), 'pool rows', out, 'farthest from the tank, yd', dict(far))
