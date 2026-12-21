import sqlite3, json, sys, statistics, collections
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
res = collections.defaultdict(list); over = 0; tot = 0
for g, name in c.execute("select guid,name from bot where class=10"):
    ev = list(c.execute("select t,payload from event where run_id=? and guid=? and feature='metrics' and type='aura' and json_extract(payload,'$.spell')=1241059 order by t", (run, g)))
    applies = [(t, json.loads(p)) for t, p in ev]
    for i, (t, d) in enumerate(applies):
        if d['what'] != 'apply': continue
        tot += 1
        # find end: next remove or next apply
        end, mode = None, None
        for t2, d2 in applies[i + 1:]:
            end = t2; mode = d2.get('remove_mode') if d2['what'] == 'remove' else 'reapply'; break
        if mode == 'reapply': over += 1
        s = 0
        for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and payload like '%1241059:%'", (run, g, t, end or t + 16000)):
            for part in json.loads(p)['absorbs'].split(','):
                if part.startswith('1241059:'): s += int(part.split(':')[1])
        res[mode].append(s)
print('applies', tot, 'reapplied while up', over)
for m, v in res.items(): print(m, len(v), 'median absorbed', statistics.median(v), 'max', max(v))
