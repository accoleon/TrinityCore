#!/usr/bin/env python3
"""sentinel.py DB RUN [UNTIL_S]: per key the fights with the Sentinel (encounter 3208), its first death in each, and the deaths from the start to the Sentinel's kill
(without a kill to the last moment read); then the deaths a key by route."""
import collections, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2]); until = int(sys.argv[3]) if len(sys.argv) > 3 else 10**6
R = collections.defaultdict(list); reached = clean = 0
for kid, inst, start, route in db.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id', (run,)).fetchall():
    s = lambda t: round((t - start) / 1000, 1) if t else None
    M = dict(db.execute('select guid,spec from keystone_member where keystone_run=?', (kid,)))
    last = {}; D = []
    for g, t, sp, src, x, y in db.execute('select guid,t,spell,(select name from unit where id=source),x/100,y/100 from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t', (run, inst, start, start + until * 1000)):
        if g in M and t - last.get(g, -10**9) > 5000: D.append((t, M[g], src, sp))
        if g in M: last[g] = t
    E = db.execute('select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and encounter_id=3208 and opened_ms>=? order by opened_ms', (run, inst, start)).fetchall()
    kill = next((e for o, e, r in E if r == 'kill'), None); D = [d for d in D if not kill or d[0] <= kill + 500]
    reached += bool(E); clean += bool(E) and E[0][2] == 'kill'
    R[route].append(len(D))
    print(route, 'i%d' % inst, 'deaths', len(D), '| Sentinel', [(s(o), s(e), r) for o, e, r in E], '|', [(s(t), sp, src, spell) for t, sp, src, spell in D])
print('reached the Sentinel', reached, 'killed it on the first try', clean)
for r, v in sorted(R.items()): print(r, v, 'a key %.2f' % (sum(v) / len(v)))
