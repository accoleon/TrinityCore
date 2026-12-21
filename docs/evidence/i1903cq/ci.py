import sqlite3, json, sys, statistics
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
per = []; gaps = []
for g, name in c.execute("select guid,name from bot where class=10"):
    casts = [t for (t,) in c.execute("select t from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and json_extract(payload,'$.spell')=1241059 order by t", (run, g))]
    for i, t in enumerate(casts):
        nxt = casts[i + 1] if i + 1 < len(casts) else t + 20000
        s = 0; last = t
        for tt, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and payload like '%1241059:%'", (run, g, t, min(nxt, t + 20000))):
            for part in json.loads(p)['absorbs'].split(','):
                if part.startswith('1241059:'): s += int(part.split(':')[1]); last = tt
        per.append((s, (last - t) / 1000, (nxt - t) / 1000))
print(len(per), 'casts; absorbed per cast median', statistics.median(x[0] for x in per), 'quartiles', statistics.quantiles([x[0] for x in per], n=4))
print('cut short by the next cast (<8 s):', sum(1 for x in per if x[2] < 8), 'median gap to next', statistics.median(x[2] for x in per))
print('last absorb s after cast median', statistics.median(x[1] for x in per))
mx = max(x[0] for x in per); print('max', mx)
