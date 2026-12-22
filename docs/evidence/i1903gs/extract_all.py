"""Every row of the dealers and their party in the +24 keystones of a recording, seconds from the key's start.
extract_all.py ARCHIVE RUN OUT.pkl [LEVEL]"""
import sqlite3, json, sys, pickle, collections as C
db, run, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]; level = int(sys.argv[4]) if len(sys.argv) > 4 else 24
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
names = dict(c.execute('select guid,name from bot'))
SPEC = {'Saed': 'Outlaw', 'Tret': 'Arms', 'Tufl': 'Feral', 'Kuko': 'Restoration', 'Viad': 'Brewmaster'}
keys = {}
for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone'", (run,)):
    d = json.loads(p)
    if d['result'] == 'running' and d['level'] == level: keys[d['instance_id']] = dict(level=level, t0=t, rows=[], members={}, group=[])
for g, p in c.execute("select guid,payload from event where run_id=? and subsystem='Group' and feature='run' and type='enter'", (run,)):
    d = json.loads(p); k = keys.get(d.get('instance_id'))
    if k: k['members'][g] = SPEC[names[g][:4]]; k['name'] = names[g][-2:]
of = {g: k for k in keys.values() for g in k['members']}
for g, t, s, f, y, x, yy, p in c.execute("select guid,t,subsystem,feature,type,x,y,payload from event where run_id=? order by t,id", (run,)):
    k = of.get(g)
    if not k:
        if s != 'Group': continue
        d = json.loads(p); k = keys.get(d.get('instance_id'))
        if not k: continue
    else: d = json.loads(p)
    q = (t - k['t0']) / 1000
    if -30 <= q <= 1300: k['rows'].append((q, g, f + '.' + y, x, yy, d))
pickle.dump(keys, open(out, 'wb'), protocol=5)
for i, k in keys.items(): print(i, k['name'], len(k['rows']), k['members'])
