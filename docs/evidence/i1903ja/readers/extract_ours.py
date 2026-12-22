"""Our creatures in the shape of extract_retail.py, from a bots-events archive.
Usage: extract_ours.py OUT.json DB:RUN ...
A cast bar's start is Combat.timeline.enemy_cast_begin, its end enemy_cast, an interrupt Combat.rotation.interrupt_outcome (by cast id). An instant cast has no row: its hits show it.
hits: `unmitigated` = clean (before armor) of a swing, `original` of a spell (after armor and the target's own reductions); engage = Group.pull.engaged."""
import collections as C, json, sqlite3, sys
RUNS, UNITS = [], []
for arg in sys.argv[2:]:
    db, run = arg.rsplit(':', 1); run = int(run); c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    q = lambda f, t: ((r[0], r[1], json.loads(r[2])) for r in c.execute("select t,guid,payload from event indexed by event_kind where subsystem=? and feature=? and type=? and run_id=? order by id", (*f.split('.'), t, run)))
    level, tank = {}, {}; inst = {}
    for t, g, d in q('Group.run', 'keystone'):
        if d.get('level') and d.get('instance_id'): level[d['instance_id']] = d['level']
    for ft in (('Group.pull', 'engaged'), ('Group.run', 'keystone'), ('Group.pull', 'kill'), ('Group.pull', 'chain')):
        for t, g, d in q(*ft):
            if g and d.get('instance_id'): inst.setdefault(g, C.Counter())[d['instance_id']] += 1
    names = {n: g for g, n in c.execute('select guid,name from bot')}
    for r in c.execute("select payload from event indexed by event_kind where subsystem='Group' and feature='pull' and type='engaged' and run_id=?", (run,)):
        d = json.loads(r[0]); g = names.get(d.get('victim'))
        if g: inst.setdefault(g, C.Counter())[d['instance_id']] += 1
    # a member that never leads: its party is its suffix's
    suffix = {}
    for g, k in inst.items(): suffix.setdefault({v: n for n, v in names.items()}.get(g, '')[-1:], C.Counter()).update(k)
    bot = {g: (inst.get(g) or suffix.get(n[-1:]) or C.Counter({0: 1})).most_common(1)[0][0] for n, g in names.items()}
    base = len(RUNS); idx = {}
    for i in sorted(level): idx[i] = len(RUNS); RUNS.append(dict(level=level[i], db=db.split('/')[-1], instance=i, tank=None, hits=True))
    U = {}; t0 = min(t for t, _, _ in q('Group.run', 'keystone'))
    def u(i, g, entry):
        if i not in idx: return None
        return U.setdefault((i, g, entry), dict(run=idx[i], level=level[i], side='ours', entry=entry, key=f'{i}.{g}', casts=[], ints=[], hits=[], cc=[], taken=[None, None], pos=[], maxhp=0, engaged=[], dealt=[], killed=[]))
    T = lambda t: round((t - t0) / 1000, 3)
    byid = {}
    for t, g, d in q('Combat.timeline', 'enemy_cast_begin'):
        x = u(d['instance_id'], d['caster_guid'], d['caster_entry'])
        if x: x['casts'].append([T(t), d['spell'], 'begin', None, d['caster_x'], d['caster_y'], d['cast_ms'], d.get('victim_yd'), d.get('rooted')]); byid[d['instance_id'], d['cast_id']] = x
    for t, g, d in q('Combat.timeline', 'enemy_cast'):
        x = u(d['instance_id'], d['caster_guid'], d['caster_entry'])
        if x: x['casts'].append([T(t), d['spell'], 'cast', None, None, None])
    for t, g, d in q('Combat.rotation', 'interrupt_outcome'):
        if d.get('result') == 'interrupted':
            x = byid.get((bot.get(g), d.get('cast')))
            if x: x['ints'].append([T(t), d.get('kick_spell'), d.get('spell')])
    ent = lambda s: (int(s.split('-')[-1], 16), int(s.split('-')[5]))
    for t, g, d in q('Group.pull', 'engaged'):
        x = u(d['instance_id'], *ent(d['guid']))
        if x: x['engaged'].append(T(t))
    sw = C.defaultdict(C.Counter)
    for t, g, d in q('Combat.damage', 'taken'):
        if not d.get('source_guid', '').startswith(('Creature', 'Vehicle')) or '-2825-' not in d['source_guid']: continue
        x = u(bot.get(g), *ent(d['source_guid']))
        if not x: continue
        av = d['outcome'] in ('dodge', 'parry', 'miss', 'immune', 'evade')
        x['hits'].append([T(t), d['spell'] or 1, int(d['kind'] == 'periodic'), g, d.get('clean') if not d['spell'] else d['original'], d['damage'], d['absorbed'], 0 if av else 1, d.get('vers_dr'), d.get('taken_auras'), d['original'], d['school'], d['outcome']])
        if not d['spell']: sw[x['run']][g] += 1
    for t, g, d in q('Combat.damage', 'done'):
        s = d.get('target_guid', '')
        if not s.startswith(('Creature', 'Vehicle')) or '-2825-' not in s: continue
        x = u(bot.get(g), *ent(s))
        if not x: continue
        if not x['dealt'] or T(t) - x['dealt'][-1][1] > 15: x['dealt'].append([T(t), T(t), 0])
        x['dealt'][-1][1] = T(t); x['dealt'][-1][2] += d['amount']
        if d.get('killed'): x['killed'].append(T(t))
    for r, k in sw.items(): RUNS[r]['tank'] = k.most_common(1)[0][0]
    UNITS += U.values()
json.dump(dict(runs=RUNS, units=UNITS), open(sys.argv[1], 'w')); print(len(RUNS), len(UNITS), [(r['level'], r['instance']) for r in RUNS])
