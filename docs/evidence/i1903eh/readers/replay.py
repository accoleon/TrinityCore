"""Replay of the changed kick decisions over the stored casts of archives i1903df and i1903dg.

Walks each party's Earth Bolts and Healing Breezes in time order with one interrupt cooldown per member. An archived kick stays with
its kicker when that interrupt is still ready in the replay, else it goes to another member in reach or the cast is lost. A completed
cast is newly stopped when an accepted order did not fire (Pummel refused in Bladestorm, a step-in that did not move, an interrupt
back in the last 300 ms handed to another member), or when it is a heal and a ready melee damage dealer stands within 25 yd with time
to walk. Positions are the last event's of the member before the cast. The hold is replayed as a longer time between casts, not as a
change of who kicks. Archives have no kick after the replay's extra stops, so the later casts are the ones archived."""
import bisect, json, math, sqlite3, statistics as st, sys
from collections import defaultdict, Counter
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import zstcache
from pathlib import Path
RT = Path('/home/accoleon/wowmidnight-runtime')
db = {a: sqlite3.connect(f"file:{zstcache.materialize(RT/'evidence'/a/'bots-events-final.sqlite.zst', RT)}?mode=ro&immutable=1", uri=True) for a in ('i1903df', 'i1903dg')}
name = {a: dict(d.execute('select guid,name from bot')) for a, d in db.items()}
rows = [r for r in json.load(open(RT/'evidence/i1903eh/ours_casts.json')) if r['spell'] in (1241214, 1297696)]
CD = {'Tret': 15, 'Viad': 15, 'Tufl': 15, 'Saed': 15, 'Kuko': 12}
# reach seen in the archive: 95th percentile of the kicker's distance at its landed kicks
pos = {}
for a, d in db.items():
    p = defaultdict(lambda: ([], []))
    for run, t, g, x, y in d.execute('select run_id,t,guid,x,y from event where x is not null and x!=0 order by t'):
        q = p[(run, name[a].get(g))]; q[0].append(t); q[1].append((x, y))
    pos[a] = p
def at(a, run, n, t):
    q = pos[a].get((run, n))
    if not q: return None
    i = bisect.bisect_right(q[0], t) - 1
    return q[1][i] if i >= 0 and t - q[0][i] < 3000 else None
def dist(r, n, t):
    p = at(r['arch'], r['run'], n, t); return math.dist(p, r['xy']) if p else 999
parties = defaultdict(list)
for r in rows: parties[(r['arch'], r['run'], r['inst'])].append(r)
seen = defaultdict(list)
for r in rows:
    if r['how'] == 'interrupted' and r.get('by'): seen[r['by'][:4]].append(dist(r, r['by'], r['end']))
reach = {k: max(6, sorted(x)[int(len(x) * .95)]) for k, x in seen.items() if x}
print('reach (yd)', {k: round(v, 1) for k, v in reach.items()}, 'kicks', {k: len(v) for k, v in seen.items()})
tot = Counter()
for key, L in parties.items():
    L.sort(key=lambda r: r['t'])
    members = {o[1] for r in L for o in r['orders']} | {r['by'] for r in L if r['how'] == 'interrupted' and r.get('by')}
    members = {m for m in members if m[:4] in CD}
    free = defaultdict(float)
    for r in L:
        big = '7+' if r['targets'] >= 7 else '<7'; sp = 'Earth Bolt' if r['spell'] == 1241214 else 'Healing Breeze'
        last = r['t'] + r['ms'] - 350
        ready = lambda n: free[n] <= last - 300
        near = lambda n: dist(r, n, last - 400) <= reach.get(n[:4], 6)
        def use(n, t): free[n] = max(t, free[n]) + CD[n[:4]] * 1000
        if r['how'] == 'interrupted':
            n = r['by']
            if n in members and not free[n] <= r['end'] + 100:
                alt = [m for m in members if ready(m) and near(m)]
                if ready(n): use(n, r['end']); tot[(sp, big, 'kicked later by the same member')] += 1
                elif alt: use(alt[0], r['end']); tot[(sp, big, 'kicked by another member')] += 1
                else: tot[(sp, big, 'LOST: no interrupt left')] += 1
            else:
                if n in members: use(n, r['end'])
                tot[(sp, big, 'kicked as archived')] += 1
        elif r['how'] == 'completed':
            late = [o for o in r['orders'] if o[2] == 'refused' and o[3] == 'cooldown' and abs(o[0] - (r['ms'] - 350)) < 40]
            got = None
            for o in late:
                if o[1] in members and ready(o[1]) and dist(r, o[1], last - 400) <= 25: got = o[1]; why = 'NEW: ordered kick that did not fire'
            if not got and late:
                alt = [m for m in members if ready(m) and near(m)]
                if alt: got = alt[0]; why = 'NEW: handed to a member whose interrupt is ready'
            if not got and sp == 'Healing Breeze':
                for m in members:
                    if m[:4] in ('Tret', 'Saed', 'Viad') and free[m] <= r['t'] + 500:
                        d = dist(r, m, r['t'] + 200)
                        if d <= 25 and max(0, d - 4) / 7 * 1000 <= r['ms'] - 900: got = m; why = 'NEW: step-in to a heal'
            if got: use(got, last - 500); tot[(sp, big, why)] += 1
            else: tot[(sp, big, 'completed')] += 1
        else: tot[(sp, big, 'stopped otherwise / died')] += 1
for sp in ('Earth Bolt', 'Healing Breeze'):
    for big in ('7+', '<7'):
        c = {k[2]: v for k, v in tot.items() if k[0] == sp and k[1] == big}; n = sum(c.values())
        new = sum(v for k, v in c.items() if k.startswith('NEW')); lost = c.get('LOST: no interrupt left', 0)
        print(f'{sp} at {big} targets: begun {n}, archive completed {c.get("completed", 0) + new}, replay completed {c.get("completed", 0) + lost} (new stops {new}, lost {lost})')
        for k, v in sorted(c.items()): print('    ', k, v)
