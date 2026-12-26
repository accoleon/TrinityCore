"""The second gather of route 23351536 per key: gather2.py ARCHIVE.sqlite[:KEY,KEY] ...
Deaths by 200 s and by the last kill, stand to last kill, Feast of Misery ticks a member, Spirits of Hunger, the wait and the errands."""
import sqlite3, json, sys, statistics as st, collections as C
N = {264: 'RSham', 62: 'Arcane', 261: 'Sub', 104: 'Guard', 71: 'Arms'}
E = (241816, 245855, 241813, 241814, 241809, 241808)
FEAST, DIVE = 1238725, 1238439
G, F, EARLY, LATE = [], [], 0, 0
for arg in sys.argv[1:]:
    path, _, ks = arg.partition(':')
    d = sqlite3.connect(f'file:{path}?mode=ro', uri=True); d.text_factory = lambda b: b.decode('utf8', 'replace')
    q = ("select id,run_id,instance_id,started_ms from keystone_run where route like '%23351536'"
         " and run_id=(select max(run_id) from keystone_run) order by id")
    for k, rn, i, s0 in d.execute(q).fetchall():
        if ks and str(k) not in ks.split(','): continue
        sec = lambda t: round((t - s0) / 1000, 1)
        M = {g: N.get(s, s) for g, s in d.execute('select guid,spec from keystone_member where keystone_run=?', (k,))}
        ev = lambda w, a, b: [(sec(t), g, json.loads(p)) for t, g, p in d.execute(
            f"select t,guid,payload from event_row where run_id=? and instance_id=? and {w} and t between ? and ? order by t", (rn, i, s0 + a * 1000, s0 + b * 1000))]
        plan = [x for x in ev("feature='pull' and type='walk_plan'", 60, 200)]
        start = next((x[0] for x in plan if x[2].get('result') == 'planned' and x[2].get('gather')), None)
        stand = next((x[0] for x in plan if 'gathered' in json.dumps(x[2]) and start and x[0] > start), None)
        c = [(sec(b), sec(e or 0), how, ent) for b, e, how, ent in d.execute(
            "select begin_ms,end_ms,end_by,u.entry from creature_combat c join unit u on u.id=c.unit where c.run_id=? and instance_id=? and begin_ms between ? and ?",
            (rn, i, s0 + 80000, s0 + 215000)) if ent in E]
        late = [x for x in c if start and x[0] >= start - 2 and (not stand or x[0] <= stand + 12)]
        last = max((x[1] for x in late if x[2] == 'killed'), default=None)
        spirits = [x for x in late if x[3] == 245855]
        dead = [(t, M.get(g)) for t, g, _ in ev("feature='death' and type='died'", 0, 260)]
        ticks = {m: d.execute('select count(*) from damage_taken where run_id=? and guid=? and spell=? and t between ? and ?', (rn, g, FEAST, s0 + 80000, s0 + 260000)).fetchone()[0] for g, m in M.items()}
        dives = d.execute(f"select count(*) from damage_taken where run_id=? and spell=? and guid in({','.join(map(str, M))}) and t between ? and ?", (rn, DIVE, s0 + 80000, s0 + 260000)).fetchone()[0] if M and all(isinstance(g, int) for g in M) else None
        passes = [(t, p['result'], p.get('wait_s'), p.get('patrols')) for t, _, p in ev("feature='pull' and type='patrol_pass'", 60, 180)]
        wiped = any(x[2] == 'evaded' and x[1] - x[0] > 10 for x in spirits)
        dt = round(last - stand, 1) if last and stand and not wiped else None
        early = [x for x in dead if x[0] <= 200]
        EARLY += bool(early); LATE += bool([x for x in dead if last and x[0] <= last])
        if dt: G.append(dt)
        mt = st.mean(ticks.values()) if ticks else 0; F.append(mt)
        print(f"{path.split('/')[-1]} key {k}: starts {start} stand {stand} last kill {last} = {dt} s; Spirits {[(x[0], x[1], x[2]) for x in spirits]}; Feast ticks {ticks}; dive ticks {dives}")
        print('    deaths', dead); print('    patrol', passes)
print('keys', len(F), 'with a death by 200 s', EARLY, '; by the last kill', LATE)
if G: print('stand to last kill, median', st.median(G), sorted(G))
if F: print('Feast ticks a member, median', st.median(F), 'worst', max(F))
