"""One smoke wave of two +24 parties: what the merged lanes did. usage: wave.py DB RUN. Seconds from each party's key start."""
import sys, json, math, sqlite3, collections as C
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
names = dict(c.execute('select guid, name from bot'))
rows = [(t, g, f, y, json.loads(p), x, z) for t, g, f, y, p, x, z in
        c.execute('select t, guid, feature, type, payload, x, y from event where run_id=? order by t, id', (run,))]
key = {d['instance_id']: (t, names[g]) for t, g, f, y, d, x, z in rows if f == 'run' and y == 'keystone' and d['result'] == 'running'}
count = {d['instance_id']: t for t, g, f, y, d, x, z in rows if f == 'run' and y == 'keystone' and d['result'] == 'countdown'}
for inst, (k, tank_name) in sorted(key.items()):
    sfx = tank_name[-2:]
    M = {g: n for g, n in names.items() if n.endswith(sfx)}
    tank = next(g for g, n in M.items() if n == tank_name)
    R = [((t - k) / 1000.0, g, f, y, d, x, z) for t, g, f, y, d, x, z in rows if g in M]
    print(f'== {sfx}: log ends {max(r[0] for r in R):.0f} s after the key')
    chain = [(t, g, d) for t, g, f, y, d, x, z in R if y == 'chain' and f == 'pull']
    begins = [t for t, g, d in chain if d['result'] == 'begin']
    stands = [t for t, g, d in chain if d['result'] == 'stand']
    regroups = [t for t, g, d in chain if d['result'] == 'regroup']
    print('   begins', len(begins), [round(t, 1) for t in begins[:8]], 'repeated within 1 s', sum(b - a < 1 for a, b in zip(begins, begins[1:])))
    print('   regroup', [round(t, 1) for t in regroups[:4]], 'stand', [round(t, 1) for t in stands[:4]])
    print('   plans', [(round(t, 1), d.get('tags'), d.get('tagger', '')[-4:]) for t, g, d in chain if d['result'] == 'stand_plan'][:4])
    print('   tags', C.Counter(d['result'] for t, g, d in chain if d['result'].startswith('tag')),
          'casts at', [round(t, 1) for t, g, d in chain if d['result'] == 'tag_cast'])
    pre = (count[inst] - k) / 1000.0
    print('   pulls or damage in the countdown:', sum(1 for t, g, f, y, d, x, z in R if pre <= t < 0 and ((f == 'pull' and y in ('pull', 'engaged')) or f == 'damage')))
    if begins and regroups and stands:
        b, rg, st = begins[0], regroups[0], stands[0]
        pos = [(t, x, z) for t, g, f, y, d, x, z in R if g == tank and x and rg <= t <= rg + 5]
        way = sum(math.dist(pos[i][1:], pos[i + 1][1:]) for i in range(len(pos) - 1))
        print(f'   tank walks {way:.0f} yd in the {pos[-1][0] - pos[0][0] if pos else 0:.1f} s after the turn back')
        lost = sum(100 * d['health_removed'] / d['max_hp'] for t, g, f, y, d, x, z in R if g == tank and f == 'damage' and y == 'taken' and rg <= t < rg + 5)
        print(f'   tank health lost in the 5 s after the turn back: {lost:.0f} percent')
        print('   speed casts:', [(round(t, 1), d.get('spell'), d.get('pace', d.get('phase'))) for t, g, f, y, d, x, z in R
              if y in ('move_ability', 'gather_speed') and d.get('result') == 'ok' and b - 1 <= t <= rg + 6 and (g == tank or y == 'gather_speed')])
        print('   tank Roll rows begin..stand:', [(round(t, 1), d.get('spell'), round(d.get('walk_yd', 0)), d.get('result')) for t, g, f, y, d, x, z in R
              if y == 'move_ability' and g == tank and b <= t <= st and d.get('name') in ('Roll', 'Chi Torpedo')])
        print('   tank hazard claims begin..stand:', sum(1 for t, g, f, y, d, x, z in R if g == tank and y == 'claim' and d.get('owner') == 'hazard' and b <= t <= st))
    end = stands[1] + 30 if len(stands) > 1 else 200
    W = [r for r in R if r[0] <= end]
    print(f'   to {end:.0f} s (30 s after the second stand):')
    print('   way rows', C.Counter(d['result'] for t, g, f, y, d, x, z in W if f == 'way'))
    print('   floor rows', C.Counter((y, d.get('result')) for t, g, f, y, d, x, z in W if f == 'floor'))
    print('   open_refused', C.Counter((d.get('kind'), d.get('role'), d.get('spell')) for t, g, f, y, d, x, z in W if y == 'open_refused').most_common(6))
    print('   gate rows', [(round(t, 1), y, d.get('result'), d.get('use_entry')) for t, g, f, y, d, x, z in W if f == 'gate'])
    print('   deaths', [(round(t, 1), M[g][:4]) for t, g, f, y, d, x, z in W if f == 'death' and y == 'died'])
    held = {}
    long = []
    for t, g, f, y, d, x, z in W:
        if f == 'owner' and y == 'claim': held.setdefault((g, d['owner']), t)
        elif f == 'owner' and y == 'release':
            s = held.pop((g, d.get('owner')), None)
            if s is not None and t - s > 15: long.append((M[g][:4], d.get('owner'), round(s, 1), round(t - s, 1)))
    print('   lanes held over 15 s:', long, 'still held at the end over 15 s:',
          [(M[g][:4], o, round(s, 1)) for (g, o), s in held.items() if end - s > 15])
