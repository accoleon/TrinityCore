#!/usr/bin/env python3
"""eqdummy.py DB NAME: a shaman's casts, and the creatures each Earthquake tick strikes."""
import collections as C, json, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
g, = db.execute('select guid from bot where name=?', (sys.argv[2],)).fetchone()
run, = db.execute('select max(run_id) from event where guid=?', (g,)).fetchone()
ticks = C.defaultdict(set); targets = C.Counter()
for t, p in db.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='done'", (run, g)):
    d = json.loads(p)
    if d['spell'] == 77478: ticks[t // 60].add(d['target_guid'])
    if d['spell'] in (1259101, 285452): targets[(d['spell'], d['target_guid'][-6:])] += 1
print('Earthquake ticks by creatures struck', sorted(C.Counter(len(v) for v in ticks.values()).items()))
print('casts', C.Counter(json.loads(p)['spell'] for p, in db.execute("select payload from event where run_id=? and guid=? and type='cast_verified'", (run, g))).most_common(8))
print('refused', C.Counter(json.loads(p).get('spell') + ' ' + json.loads(p).get('result', '') for p, in db.execute("select payload from event where run_id=? and guid=? and type='cast_refused'", (run, g))).most_common(5))
print('Voltaic Blaze and Lava Burst by target', targets.most_common(4))
