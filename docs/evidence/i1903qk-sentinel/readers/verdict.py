#!/usr/bin/env python3
"""verdict.py DB RUN: each key's fights with the Sentinel of Winter (encounter 3208), their time beside the log's, the deaths in them, the immunities pressed
to end a root and whether a circle needed one within its cooldown."""
import collections, json, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
LOG = {'log-24460440': 200.2, 'log-23320902': 199.0, 'log-23351536': 166.6, 'blood': 247.4}   # first blow on the boss to its death; blood's log is a +24 key
def log_of(specs):   # the log a party is staged as: a party may play another log's route
    return 'log-24460440' if 268 in specs else 'blood' if 250 in specs else 'log-23320902' if 257 in specs else 'log-23351536'
first = clean = fast = 0
for kid, inst, start, route in db.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id', (run,)).fetchall():
    M = dict(db.execute('select guid,spec from keystone_member where keystone_run=?', (kid,)))
    E = db.execute('select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and encounter_id=3208 and opened_ms>=? order by opened_ms', (run, inst, start)).fetchall()
    kill = next((e for e in E if e[2] == 'kill'), None); D = []; last = {}
    a = E[0][0] if E else start; b = kill[1] + 500 if kill else 10**15
    for g, t, sp, src in db.execute('select guid,t,spell,(select name from unit where id=source) from damage_taken where run_id=? and instance_id=? and killed=1 and t>=? order by t', (run, inst, start)):
        if g in M and t - last.get(g, 0) > 5000: D.append((t, M[g], src, sp))
        last[g] = t
    at = [d for d in D if a <= d[0] <= b]; before = len([d for d in D if d[0] < a])
    ok = bool(E) and E[0][2] == 'kill'; first += ok; clean += ok and not at
    sec = (kill[1] - kill[0]) / 1000 if kill else 0
    own = log_of(set(M.values())); fast += ok and sec / LOG[own] <= 1.25
    print(own, 'on', route, 'i%d' % inst, 'pulled %.0f' % ((a - start) / 1000), [r for _, _, r in E], '%.1f s, %.2f of the log' % (sec, sec / LOG[own]), 'deaths before', before, 'at the boss', [('%.1f' % ((t - start) / 1000), s, src, sp) for t, s, src, sp in at])
print('killed on the first try', first, 'of them without a death', clean, 'within 1.25 of the log', fast)
R = [(t, i, json.loads(p)) for t, i, p in db.execute("select t,instance_id,payload from event_row where run_id=? and type='root_order'", (run,))]
print('root orders', collections.Counter(p['name'] for _, _, p in R).most_common())
