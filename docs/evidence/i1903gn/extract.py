"""One pickle per keystone of a party recording: every row the priority readers need, seconds from the key's start.
extract.py ARCHIVE RUN_ID OUT.pkl [LAST_SECOND]"""
import sqlite3, json, sys, pickle, collections as C
db, run, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]; last = float(sys.argv[4]) if len(sys.argv) > 4 else 1300
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
names = dict(c.execute('select guid,name from bot'))
SPEC = {'Saed': 'Outlaw', 'Tret': 'Arms', 'Tufl': 'Feral', 'Kuko': 'Restoration', 'Viad': 'Brewmaster'}
keys = {}
for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone'", (run,)):
    d = json.loads(p)
    if d['result'] == 'running': keys[d['instance_id']] = dict(level=d['level'], t0=t, name='', rows=C.defaultdict(list), members={})
for g, p in c.execute("select guid,payload from event where run_id=? and subsystem='Group' and feature='run' and type='enter'", (run,)):
    d = json.loads(p); k = keys.get(d.get('instance_id'))
    if k and g in names: k['members'][g] = SPEC[names[g][:4]]; k['name'] = names[g][-2:]
of = {g: k for k in keys.values() for g in k['members']}
WANT = {('damage', 'done'), ('damage', 'taken'), ('rotation', 'cast_verified'), ('rotation', 'cast_unverified'), ('cooldown', 'cast'), ('target', 'assist'),
        ('target', 'threat_hold'), ('controller', 'order'), ('controller', 'stand_focus'), ('controller', 'guard_caster'), ('timeline', 'enemy_cast_begin'),
        ('timeline', 'enemy_cast'), ('timeline', 'entry'), ('death', 'died'), ('death', 'revived'), ('pull', 'capacity'), ('pull', 'chain'), ('pull', 'stand'), ('pull', 'engaged'),
        ('pull', 'kill'), ('rotation', 'interrupt'), ('rotation', 'interrupt_outcome'), ('damage', 'white'), ('rotation', 'cast_refused'), ('pull', 'add')}
for g, t, f, y, p in c.execute("select guid,t,feature,type,payload from event where run_id=? and subsystem in ('Combat','Group') order by t", (run,)):
    if (f, y) not in WANT: continue
    d = json.loads(p); k = keys.get(d.get('instance_id')) or of.get(g) or of.get(d.get('bot_guid'))
    if not k: continue
    s = (t - k['t0']) / 1000
    if -5 <= s <= last: k['rows'][f + '.' + y].append((s, g, d))
for k in keys.values(): k['rows'] = dict(k['rows'])
pickle.dump(keys, open(out, 'wb'))
for i, k in keys.items(): print(i, k['name'], k['level'], {n: len(v) for n, v in k['rows'].items()})
