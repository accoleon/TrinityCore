#!/usr/bin/env python3
"""eye.py DB RUN: at each Frozen Tempest 1235656 of the Sentinel of Winter that starts to storm (4 s after its cast begins): the members more than 10 yd from the boss, each
with its open orders; and how many ticks from outside the eye (1297749) the storm's 8 s dealt."""
import json, math, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
storms = out = bare = hits = 0; far = []
for kid, inst, start, route in db.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id', (run,)).fetchall():
    M = dict(db.execute('select guid,role from keystone_member where keystone_run=?', (kid,)))
    for a, b in db.execute('select opened_ms,ended_ms from encounter where run_id=? and instance_id=? and encounter_id=3208 and opened_ms>=?', (run, inst, start)).fetchall():
        B = db.execute("select t,c.x/100.0,c.y/100.0,spell from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 and t between ? and ? order by t", (run, inst, a, b)).fetchall()
        S = [q[0] for q in B if q[3] == 1235656]; begins = [t for i, t in enumerate(S) if i == 0 or t - S[i - 1] > 20000]
        O = [(t, g, json.loads(p)) for t, g, p in db.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ?", (run, inst, a, b))]
        for s in begins:
            t = s + 4000
            if t > b: continue
            storms += 1; boss = min(B, key=lambda q: abs(q[0] - t))
            hits += db.execute('select count(*) from damage_taken where run_id=? and instance_id=? and spell=1297749 and t between ? and ?', (run, inst, t, t + 9000)).fetchone()[0]
            for g, role in M.items():
                p = db.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1', (run, g, t - 1500, t + 1500, t)).fetchone()
                if not p: continue
                yd = math.hypot(p[0] - boss[1], p[1] - boss[2]); far.append(yd)
                if yd <= 10: continue
                last = {}
                for tt, gg, q in O:
                    if gg == g and tt <= t: last[q['order_id']] = q
                mine = [(q['kind'], q.get('spell_name'), q['state'], 'side' if q.get('side') else '') for q in last.values() if q['state'] in ('issued', 'accepted', 'fired')]
                out += 1; bare += not mine
                print(route, f'i{inst}', '%.1f s' % ((t - a) / 1000), role, '%.1f yd' % yd, mine or 'NO ORDER')
print('storms', storms, 'members outside the eye as it starts', out, 'of', len(far), 'without an order', bare, '| ticks from outside', hits)
