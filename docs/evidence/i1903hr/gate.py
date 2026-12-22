"""The Berry Bush errand per +24 party. usage: gate.py DB RUN. Seconds from each party's key start."""
import sys, json, math, sqlite3, collections as C

STRIKER = 245752      # the Keen-Eyed Striker the use of Berry Bush 244941 calls
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
run = int(sys.argv[2])
names = dict(c.execute('select guid, name from bot'))
rows = [(t, g, f, y, json.loads(p), x, z) for t, g, f, y, p, x, z in
        c.execute('select t, guid, feature, type, payload, x, y from event where run_id=? order by t, id', (run,))]
key = {d['instance_id']: (t, g) for t, g, f, y, d, x, z in rows if f == 'run' and y == 'keystone' and d['result'] == 'running'}


def r1(v):
    return None if v is None else round(v, 1)


for inst, (k, tank) in sorted(key.items()):
    sfx = names[tank][-2:]
    M = {g: n for g, n in names.items() if n.endswith(sfx)}
    short = lambda g: M.get(g, str(g))[:4]
    R = [((t - k) / 1000.0, g, f, y, d, x, z) for t, g, f, y, d, x, z in rows if g in M]
    chain = [(t, g, d) for t, g, f, y, d, x, z in R if f == 'pull' and y == 'chain']
    begins = [t for t, g, d in chain if d['result'] == 'begin']
    stands = [t for t, g, d in chain if d['result'] == 'stand']
    regroups = [t for t, g, d in chain if d['result'] == 'regroup']
    end = stands[1] + 30 if len(stands) > 1 else max(r[0] for r in R)
    W = [r for r in R if 0 <= r[0] <= end]
    b = begins[0] if begins else None
    print(f'== {sfx}: begin {r1(b)}, turn back {r1(regroups[0] if regroups else None)}, stands {[r1(s) for s in stands[:3]]}, read to {end:.0f}; '
          f'begin again within 1 s: {sum(q - p < 1 for p, q in zip(begins, begins[1:]))}')
    for t, g, f, y, d, x, z in W:
        if f == 'gate' and y == 'called':
            print(f"   {t:6.1f} called {d['result']:5} entry {d['use_entry']} arrive_s {d['arrive_s']:.1f} proj_kill_s {d['proj_kill_s']:.1f} "
                  f"proj_survival_s {d['proj_survival_s']:.1f} drawing {d['drawing']}")
        elif f == 'gate' and y == 'errand':
            print(f"   {t:6.1f} errand {short(g)} {d['use_entry']} after begin {r1(t - b) if b is not None else None} yd {d['yd']:.0f} detour_yd {d['detour_yd']:.0f}")
        elif f == 'gate' and y == 'use':
            print(f"   {t:6.1f} use {short(g)} {d.get('use_entry')} {d['result']} errand {d.get('errand')}")
        elif f == 'gate' and y == 'turned_back':
            print(f"   {t:6.1f} turned_back {short(g)} yd left {d['yd']:.0f} detour_yd {d['detour_yd']:.0f} drawing {d['drawing']}")
    print('   way rows with result errand:', [(r1(t), short(g)) for t, g, f, y, d, x, z in W if f == 'way' and d.get('result') == 'errand'],
          '; way rows', dict(C.Counter(d['result'] for t, g, f, y, d, x, z in W if f == 'way')))
    taggers = {d.get('tagger') for t, g, d in chain if d['result'] == 'stand_plan'}
    print('   tagger', sorted(t[:4] for t in taggers if t), 'tag rows', [(r1(t), d['result'], short(g)) for t, g, d in chain
          if d['result'].startswith('tag') and t <= (stands[0] + 5 if stands else end)])
    used = [(t, g, d) for t, g, f, y, d, x, z in W if f == 'gate' and y == 'use' and d.get('use_entry') == 244941 and d['result'] == 'used']
    deaths = [(r1(t), short(g)) for t, g, f, y, d, x, z in W if f == 'death' and y == 'died']
    if regroups:
        rg = regroups[0]
        lost = sum(100 * d['health_removed'] / d['max_hp'] for t, g, f, y, d, x, z in R if g == tank and f == 'damage' and y == 'taken' and rg <= t < rg + 5)
        print(f'   tank health lost in the 5 s after the turn back: {lost:.0f} percent')
    print('   deaths', deaths)
    first = {}
    for t, g, f, y, d, x, z in W:
        if f == 'damage' and y == 'done' and g in M:
            first.setdefault(g, t)
    print('   first damage', {short(g): r1(t) for g, t in sorted(first.items(), key=lambda q: q[1])})
    if not used:
        continue
    ut, user, _ = used[0]
    plan = next(d for t, g, d in chain if d['result'] == 'stand_plan')
    at = next(((t, x, z) for t, g, f, y, d, x, z in R if g == user and x and t > ut and math.dist((x, z), (plan['x'], plan['y'])) <= 8), None)
    arrive = at[0] if at else None
    hp = [(100 * (d['hp']) / d['max_hp'], t) for t, g, f, y, d, x, z in R if g == user and f == 'damage' and y == 'taken' and ut - 0.5 <= t <= (arrive or ut + 20)]
    low = min(hp) if hp else None
    pos, back = {}, None
    for t, g, f, y, d, x, z in R:
        if x and g in (tank, user):
            pos[g] = (x, z)
            if t > ut and len(pos) == 2 and math.dist(pos[tank], pos[user]) <= 8:
                back = t
                break
    print(f'   user {short(user)} used at {ut:.1f}, within 8 yd of the tank at {r1(back)}, of the planned stand at {r1(arrive)}; lowest health until then '
          f'{f"{low[0]:.0f} percent at {low[1]:.1f}" if low else "no damage taken"}')
    # the summoned Striker: whom it hits and where those members stand
    hits = [(t, g, d, x, z) for t, g, f, y, d, x, z in R if f == 'damage' and y == 'taken' and d.get('source_entry') == STRIKER]
    for g in M:
        h = [q for q in hits if q[1] == g]
        if h:
            lost = sum(100 * q[2]['health_removed'] / q[2]['max_hp'] for q in h)
            print(f'   Striker hits {short(g)}: {len(h)} from {h[0][0]:.1f} to {h[-1][0]:.1f}, {lost:.0f} percent of health')
    near = [(t, g, x, z, d) for t, g, f, y, d, x, z in R if f == 'damage' and y == 'done' and d.get('target_entry') == STRIKER]
    path = []
    for t, g, x, z, d in [(q[0], q[1], q[3], q[4], q[2]) for q in hits if q[2]['spell'] == 0]:
        if x and (not path or t - path[-1][0] >= 2):
            path.append((r1(t), short(g), round(math.dist((x, z), (plan['x'], plan['y'])))))
    print('   Striker melee victim (time, who, yd from the planned stand):', path[:8])
    killed = [r1(q[0]) for q in near if q[4].get('killed')]
    print(f'   Striker struck by the party from {r1(near[0][0]) if near else None}, killed {killed[:1]}')
