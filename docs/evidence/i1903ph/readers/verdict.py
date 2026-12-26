# verdict.py DB RUN : per key the passage, the deaths, the creatures members woke, the Sentinel's fight with who is in it, the squalls
import sys, sqlite3, json, math
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); rn = int(sys.argv[2])
LOGGED = set(range(12195079, 12195085))   # the pack every log carries into the Sentinel and the Terra Rumbler of pull 31
SP = {}
for kr, inst, route, st, end, res, forces in d.execute('select id,instance_id,route,started_ms,ended_ms,result,forces from keystone_run where run_id=?', (rn,)).fetchall():
    M = dict(d.execute('select guid,spec from keystone_member where keystone_run=?', (kr,))); s = lambda t: (t - st) / 1000
    print(f'## {inst} {route} forces {forces} result {res} ended {s(end) if end else None}')
    ev = lambda f, ty: [(t, g, json.loads(p)) for t, g, p in d.execute('select t,guid,payload from event_row where run_id=? and instance_id=? and feature=? and type=? order by t', (rn, inst, f, ty))]
    for t, g, j in ev('passage', 'result'): print('  passage %.0f' % s(t), j.get('passage'), j.get('result'), j.get('why', ''), 'woke', j.get('woke', j.get('awake', '')), 'ms', j.get('ms'))
    for t, g, j in ev('pull', 'engaged'):
        SP[j['guid']] = j['spawn_id']
        v = d.execute('select spec from keystone_member where keystone_run=? and name=?', (kr, j['victim'])).fetchone()
        if v and v[0] not in (268, 250) and 12195031 <= j['spawn_id'] <= 12195087: print('  woke %.0f' % s(t), v[0], j['name'], j['spawn_id'], 'in pack' if j['in_pack'] else 'off pull')
    for t, g, x, y, sp, src, dm, mx in d.execute("select t,guid,x/100.0,y/100.0,spell,source,damage,max_hp from damage_taken where run_id=? and instance_id=? and killed=1 order by t", (rn, inst)).fetchall():
        n = d.execute('select name from unit where id=?', (src,)).fetchone()
        if g in M: print('  DEATH %.1f' % s(t), M[g], 'at (%.0f,%.0f)' % (x, y), 'by', n and n[0], sp, '%d%%' % (100 * dm / mx))
    for b, e, by, why, ehp, u in d.execute("select begin_ms,end_ms,end_by,reason,end_hp,unit from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=244100 order by begin_ms", (rn, inst)).fetchall():
        e = e or b + 400000
        h = d.execute('select min(t) from damage_done where run_id=? and instance_id=? and target=? and t>=?', (rn, inst, u, b - 3000)).fetchone()[0]
        near = sorted((round(math.hypot(r[0] / 100 - 4587, r[1] / 100 + 5214)), sp) for g, sp in M.items() for r in d.execute('select x,y from member_sample where guid=? and t<=? order by t desc limit 1', (g, b)))
        co = [(SP.get(gu, 0), n, round(s(cb)), round(s(ce)) if ce else None) for gu, n, cb, ce in d.execute("select u.guid,name,begin_ms,end_ms from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and begin_ms<? and (end_ms is null or end_ms>?) and entry<>244100", (rn, inst, e, b)) if SP.get(gu)]
        print('  SENTINEL %.1f to %.1f' % (s(b), s(e)), by, why, 'end hp', ehp, 'first hit %+.1f' % ((h - b) / 1000 if h else 99), 'members yd', near)
        print('     beside it:', [c for c in co if c[0] in LOGGED], 'NOT LOGGED:', [c for c in co if c[0] not in LOGGED])
    c = d.execute("select count(distinct begin_ms/3000) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and name='Raging Squall'", (rn, inst)).fetchone()[0]
    H = d.execute("select t,guid,damage,max_hp,killed from damage_taken where run_id=? and instance_id=? and spell in(1235641,1235640) order by t", (rn, inst)).fetchall()
    print('  squall casts', c, 'touches', [('%.0f' % s(t), M.get(g), '%d%%' % (100 * dm / mx), 'KILLED' if k else '') for t, g, dm, mx, k in H])
