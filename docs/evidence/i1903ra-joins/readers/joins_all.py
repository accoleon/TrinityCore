"""Creatures that began to fight without being in the pull's plan: first touch, distances, what each member was on, what followed.
joins_all.py [--until 420] [--json OUT] NAME=ARCHIVE..."""
import sqlite3, sys, json, math, collections as C
a = sys.argv[1:]; until = 420; out = None
while a and a[0].startswith('--'):
    if a[0] == '--until': until = float(a[1])
    if a[0] == '--json': out = a[1]
    a = a[2:]
ALL = []
for spec in a:
    n, p = spec.split('='); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True); run = c.execute('select max(run_id) from keystone_run').fetchone()[0]
    U = {i: (e, nm) for i, e, nm in c.execute('select id,entry,name from unit')}
    keys = c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id', (run,)).fetchall()
    for k, i, st, rt in keys:
        M = {g: (nm, s, r) for g, nm, s, r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?', (k,))}
        ev = [(t, ty, json.loads(pl)) for t, ty, pl in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and type in('engaged','chain','pull','route_pull','add','area_hit','walk_plan') and t between ? and ? order by t", (run, i, st, st + until * 1000 + 8000))]
        named = C.defaultdict(list)
        for t, ty, j in ev:
            if ty in ('chain', 'route_pull') and j.get('spawn_id') and j.get('result') not in ('refused',): named[j['spawn_id']].append(t)
            for s in str(j.get('pack_spawns', '')).split(','):
                if s.strip().isdigit(): named[int(s)].append(t)
        eng = {}
        for t, ty, j in ev:
            if ty == 'engaged' and j['spawn_id']: eng.setdefault(j['guid'], (t, j))
        dead = [(t, g) for t, g in c.execute("select t,guid from event_row where run_id=? and feature='death' and type='died' and instance_id=? order by t", (run, i))]
        first = {}
        for uid, gd, e, nm, b, en, x, y, by in c.execute("select u.id,u.guid,u.entry,u.name,begin_ms,end_ms,begin_x,begin_y,end_by from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and begin_ms between ? and ? order by begin_ms", (run, i, st, st + until * 1000)):
            if gd in first: continue
            first[gd] = 1
            if gd not in eng: continue
            te, j = eng[gd]
            if j['in_pack']: continue
            sp = j['spawn_id']
            near_plan = [round((t - b) / 1000, 1) for t in named.get(sp, []) if -25000 <= t - b <= 1500]
            hit = c.execute("select t,guid,spell,source from damage_done where run_id=? and instance_id=? and target=? and t between ? and ? order by t limit 1", (run, i, uid, b - 4000, b + 600)).fetchone()
            ah = [q for t, ty, q in ev if ty == 'area_hit' and q.get('target_guid') == gd and abs(t - b) < 4000]
            tg = c.execute("select target from creature_sample where run_id=? and instance_id=? and unit=? and t>=? order by t limit 1", (run, i, uid, b)).fetchone()
            tgt = U.get(tg[0], (0, '?'))[1] if tg and tg[0] else None
            # neighbours that began to fight at the same moment or just before within 12 yd: the creature may have been called
            nb = [(q[1], round((q[2] - b) / 1000, 1), round(math.dist((x, y), (q[3], q[4])))) for q in c.execute("select u.entry,u.name,begin_ms,begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and begin_ms between ? and ? and u.id<>?", (run, i, b - 2500, b + 50, uid)) if math.dist((x, y), (q[3], q[4])) < 14]
            D = []
            for g, (mn, s, r) in M.items():
                q = c.execute("select t,x,y,z,flags,target from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1", (run, g, b - 1500, b + 1500, b)).fetchone()
                if not q: continue
                mn_d = min((math.dist((x, y), (v[0] / 100, v[1] / 100)) for v in c.execute("select x,y from member_sample where run_id=? and guid=? and t between ? and ?", (run, g, b - 1500, b + 300))), default=999)
                cl = c.execute("select t,json_extract(payload,'$.owner'),json_extract(payload,'$.caller') from event_row where run_id=? and guid=? and feature='owner' and type='claim' and t<=? and t>? order by t desc limit 1", (run, g, b, b - 12000)).fetchone()
                D.append((round(mn_d, 1), mn, r, s, f"{cl[1]}/{cl[2]}@{(cl[0]-b)/1000:.1f}" if cl else '-', 'dead' if any(g == dg and b - 60000 < dt < b for dt, dg in dead) else ''))
            D.sort()
            life = (en - b) / 1000 if en else None
            dd = [M[g][2] for t, g in dead if g in M and b <= t <= (en or b + 60000) + 1000]
            wipe = len([1 for t, g in dead if b - 8000 < t < b]) 
            ALL.append(dict(set=n, key=k, route=rt, t=round((b - st) / 1000, 1), entry=e, name=nm, spawn=sp, x=round(x), y=round(y), victim=j['victim'], eng_dt=round((te - b) / 1000, 1), target=tgt, plan=near_plan[-2:], hit=hit and dict(dt=round((hit[0] - b) / 1000, 2), by=M.get(hit[1], ('?', 0, '?'))[0], spell=hit[2], src=U.get(hit[3], (0, None))[1] if hit[3] else None), area=[(q['spell'], q['caster'], q['pet'], q['caster_yd']) for q in ah][:2], near=D[:5], beside=nb[:3], life=life and round(life), end=by, deaths=dd))
if out: json.dump(ALL, open(out, 'w'))
for r in ALL:
    print(f"{r['set']} k{r['key']} {r['route'][-8:]} {r['t']:6.1f} {r['entry']} {r['name'][:22]} {r['spawn']} ({r['x']},{r['y']}) tgt={r['target']} vic={r['victim']}+{r['eng_dt']} plan={r['plan']} hit={r['hit']} area={r['area']} beside={r['beside']} life={r['life']}{r['end']} deaths={len(r['deaths'])}")
    print('      ', ' | '.join(f"{d[0]} {d[2]} {d[3]} {d[4]}{d[5]}" for d in r['near'][:3]))
