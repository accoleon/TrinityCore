#!/usr/bin/env python3
"""shroud_ours.py DB RUN: every Winter's Shroud 1235829 that landed in a fight with the Sentinel of Winter 3208: the kick orders for that cast of that core (states and
reasons), how far each member stood from it as it ended, whether the cast had an order at all, and the reasons over all landings."""
import collections, json, math, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
tot, casts, stopped, fights = collections.Counter(), 0, 0, 0
for kid, inst, start, route in db.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id', (run,)).fetchall():
    M = dict(db.execute('select guid,spec from keystone_member where keystone_run=?', (kid,)))
    for a, b in db.execute('select opened_ms,ended_ms from encounter where run_id=? and instance_id=? and encounter_id=3208 and opened_ms>=?', (run, inst, start)).fetchall():
        fights += 1; b = b or 10**15
        rows = [(t, g, f, y, json.loads(p)) for t, g, f, y, p in db.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and payload like '%1235829%' and type in ('order','kick_refused','kick_unassigned','interrupt_outcome','interrupts_short')", (run, inst, a, b))]
        stopped += sum(r[3] == 'interrupt_outcome' and r[4].get('result') == 'interrupted' for r in rows)
        land = {}
        for t, src in db.execute('select t,source from damage_taken where run_id=? and instance_id=? and spell=1235829 and t between ? and ? order by t', (run, inst, a, b)):
            k = next((k for k in land if k[1] == src and t - k[0] < 1500), None)
            if k is None: land[t, src] = 1
        for (t, src), _ in land.items():
            u = db.execute("select begin_x,begin_y,begin_ms from creature_combat where run_id=? and instance_id=? and unit=?", (run, inst, src)).fetchone()
            yd = {}
            for g in M:
                p = db.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1', (run, g, t)).fetchone()
                if u and p: yd[M[g]] = round(math.hypot(p[0] - u[0], p[1] - u[1]))
            low = collections.defaultdict(list)
            for tt, g, f, y, p in rows:
                if t - 2700 <= tt <= t + 50 and y == 'order' and p.get('kind') == 'kick': low[p['caster_guid'], p['cast_id']].append((round((tt - t) / 1000, 1), M.get(g), p['state'], p['reason']))
            why = [(round((tt - t) / 1000, 1), M.get(g), y, p.get('why') or p.get('reason')) for tt, g, f, y, p in rows if t - 2700 <= tt <= t + 50 and y in ('kick_refused', 'kick_unassigned')]
            print(route, f'i{inst}', '%.1f s into the fight, core age %.1f' % ((t - a) / 1000, (t - u[2]) / 1000 if u else -1), 'yards', yd)
            for k, v in low.items(): print('    order for core', k, [x for x in v if x[2] != 'accepted'])
            print('    ', why)
            tot.update({y + ':' + str(w) for _, _, y, w in why} or {'no line'})
print('fights', fights, 'casts stopped', stopped, 'reasons', tot.most_common())
