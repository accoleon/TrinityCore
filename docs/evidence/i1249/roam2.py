import sqlite3, json, sys, collections
db = sqlite3.connect(sys.argv[1])
only = collections.Counter(); both = 0; tot = 0
for t, p in db.execute("select t, payload from event where type='move_refused'"):
    p = json.loads(p)
    if p.get('kind') != 'chase' or 'nearest_yd' not in p: continue
    tot += p['refused']
    sm = p['nearest_yd'] - p['nearest_aggro_yd'] - 5 - p['extra_yd']
    if abs(sm - p['margin_yd']) <= 0.05: continue
    if sm >= 0: only[(p['nearest_name'], p['nearest_spawn'])] += p['refused']
    else: both += p['refused']
print('total', tot, 'roam-only (nearest creature static-clear)', sum(only.values()), 'roam where nearest also static-blocked', both)
print(only.most_common(10))
