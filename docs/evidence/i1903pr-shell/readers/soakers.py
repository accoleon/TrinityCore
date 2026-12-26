#!/usr/bin/env python3
"""soakers.py DB RUN: every order to soak beside the whole party's circle (Frozen Tempest, 10 yd round the Sentinel): the presses of its immunity, where the soaker stood
sample by sample against that circle, whether an immunity stood, the ticks from outside it took (1297749), how the order ended, and what the circle then did
(1263590 soaked, 1263597 not). Then every tick from outside on any member."""
import json, math, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
IMMUNE = (642, 48707, 31224, 45438, 186265, 1022, 204018)
YD = 10.0
spec = {}
for g, s in db.execute('select guid,spec from keystone_member'): spec[g] = s
bare = orders = 0; ends = {}
for kid, inst, start, route in db.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id', (run,)).fetchall():
    s = lambda t: round((t - start) / 1000, 1)
    ev = [(t, g, ty, json.loads(p)) for t, g, ty, p in db.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t>=? and type in ('order','soak_shell') order by t", (run, inst, start))]
    by = {}
    for t, g, ty, j in ev:
        if ty == 'order' and j['kind'] == 'soak' and j.get('side'): by.setdefault((j['order_id'], g), []).append((t, j['state'], j.get('reason', ''), j['land_in_ms']))
    boss = db.execute("select c.t,c.x/100.0,c.y/100.0 from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=244100 and c.t>=? order by c.t", (run, inst, start)).fetchall()
    for (oid, g), st in sorted(by.items()):
        orders += 1; a, b = st[0][0], st[-1][0]
        up = []; since = {}
        for t, sp, what in db.execute(f"select t,spell,what from member_aura where run_id=? and guid=? and spell in {IMMUNE} and t<=? order by t", (run, g, b + 500)):
            if what == 0: since[sp] = t
            elif what == 2 and sp in since: up.append((since.pop(sp), t, sp))
        up += [(t, b + 9999, sp) for sp, t in since.items()]
        track, bad = [], []
        for t, x, y in db.execute('select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t', (run, g, a - 300, b + 100)):
            near = min(boss, key=lambda r: abs(r[0] - t), default=None)
            if not near: continue
            yd = math.hypot(x - near[1], y - near[2]); im = [sp for lo, hi, sp in up if lo <= t <= hi]
            track.append(f"{yd:.1f}{'*' if im else ''}")
            if yd > YD and not im and any(ty == 'soak_shell' for _, gg, ty, _ in ev if gg == g): bad.append((s(t), round(yd, 1)))
        ticks = [(s(t), 100 * d // m) for t, d, m in db.execute('select t,health_removed,max_hp from damage_taken where run_id=? and guid=? and spell=1297749 and t between ? and ?', (run, g, a, b + 300))]
        shell = [(s(t), j['spell'], j['result'], round(j['whole_yd'], 1) if 'whole_yd' in j else None, j.get('remaining_ms')) for t, gg, ty, j in ev if ty == 'soak_shell' and gg == g and j['order_id'] == oid]
        land = a + st[0][3]
        did = db.execute('select spell,count(*),max(100*health_removed/max_hp),sum(killed) from damage_taken where run_id=? and instance_id=? and spell in (1263590,1263597) and t between ? and ? group by spell', (run, inst, land - 1500, land + 2500)).fetchall()
        state = st[-1][1] + (':' + st[-1][2] if st[-1][2] else ''); ends[state] = ends.get(state, 0) + 1
        bare += bool(ticks)
        print(f"{route} i{inst} order {oid} spec {spec.get(g)} {s(a)}-{s(b)} {state} shell {shell} yd (* immune) {' '.join(track)} | outside ticks {ticks} | circle {did}")
print('side orders', orders, 'ends', ends, 'soakers with a tick from outside', bare)
n = 0
for t, g, inst, h, m, k in db.execute('select t,guid,instance_id,health_removed,max_hp,killed from damage_taken where run_id=? and spell=1297749 order by instance_id,t', (run,)):
    n += 1; st = db.execute('select started_ms from keystone_run where run_id=? and instance_id=?', (run, inst)).fetchone()[0]
    print('  tick from outside i%d %.1f spec %s %d%% %s' % (inst, (t - st) / 1000, spec.get(g), 100 * h // m, 'KILLED' if k else ''))
print('ticks from outside', n)
