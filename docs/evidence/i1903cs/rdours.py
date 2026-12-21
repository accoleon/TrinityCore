"""Our Brewmasters' Refreshing Drink 1265145 ticks on themselves per attack power (the nearest auto attack row's ap within
3 s) and the versatility there. usage: rdours.py DB RUN"""
import sqlite3, json, sys, statistics, bisect
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
rs, vs = [], []
for g, name in c.execute("select guid,name from bot where class=10"):
    w = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='white' order by t", (run, g))]
    ts = [t for t, _ in w]
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='heal' and type='done' and json_extract(payload,'$.spell')=1265145", (run, g)):
        d = json.loads(p)
        if d.get('target') != name or d.get('crit'): continue
        i = bisect.bisect_left(ts, t)
        best = min((j for j in (i - 1, i) if 0 <= j < len(ts)), key=lambda j: abs(ts[j] - t), default=None)
        if best is None or abs(ts[best] - t) > 3000: continue
        ap = w[best][1]['ap']; rs.append((d['amount'] + d.get('absorbed', 0)) / ap); vs.append(w[best][1].get('vers_pct', 0))
print(f"ticks {len(rs)}: raw/AP median {statistics.median(rs):.2f} quartiles {[round(x,2) for x in statistics.quantiles(rs, n=4)]}; vers_pct median {statistics.median(vs):.1f}")
