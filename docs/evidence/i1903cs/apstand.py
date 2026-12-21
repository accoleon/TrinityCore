"""Our Brewmasters' attack power (auto attack rows) and versatility per 5 s from the first stand (pull chain 'stand').
usage: apstand.py DB RUN"""
import sqlite3, json, sys, statistics, collections
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
bins = collections.defaultdict(list)
for g, name in c.execute("select guid,name from bot where class=10"):
    r = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
    if not r: continue
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='white' and t between ? and ?", (run, g, r - 10000, r + 40000)):
        bins[int((t - r) // 5000) * 5].append(json.loads(p)['ap'])
print(' '.join(f"{k:+d}s:{int(statistics.median(v))}(n{len(v)})" for k, v in sorted(bins.items())))
