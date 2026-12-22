"""afights.py SET [suffix ...]: every fight of the Avatar of Determination 241869, one block a fight. SET names an archive and run (SETS).
Seconds are from the Avatar's first contact. `fights(set)` gives the fights as dicts to the other readers."""
import sqlite3, json, collections, bisect, math, sys, re
RAW = '/home/accoleon/wowmidnight-runtime/scratch-i1903iu/raw/'
SETS = dict(p5=('p5', 2), p6=('if', 5), hz1=('hz', 2), hz2=('hz', 3), iu1=('iu1', None), iu2=('iu2', None), iu3=('iu3', None))
SP = {'Viad': 'Brew', 'Kuko': 'Resto', 'Tufl': 'Feral', 'Tret': 'Arms', 'Saed': 'Outlaw'}
TOMB, TOMBC, PULV, AV, TOMBN = 1241464, 1241463, 1240280, 241869, 246591
KIND = {241869: 'Avatar', 241872: 'Mauler', 241874: 'Frostfang', 241876: 'Revenant', 241911: 'Rumbler', 250478: 'Squall', 241808: 'Matriarch', 241809: 'Yearling', 241814: 'Tender', 241816: 'Striker', 245855: 'Spirit', 241813: 'Gatherer', 246591: 'Tomb'}
NAMEHZ1 = '/home/accoleon/wowmidnight/stacks/active/i1903iu/tree/docs/evidence/i1903hz/readers/names_hz1.json'
class Pos:
    def __init__(s, rows): s.t = [r[0] for r in rows]; s.r = rows
    def at(s, t): i = bisect.bisect_right(s.t, t); return s.r[max(0, i - 1)][1:] if s.r else None
def fights(st, only=()):
    db, run = SETS[st]; c = sqlite3.connect(f'file:{RAW}{db}.sqlite?mode=ro', uri=True)
    run = run or c.execute('select max(run_id) from event').fetchone()[0]
    n = {int(g): x for g, x in json.load(open(NAMEHZ1)).items()} if st == 'hz1' else dict(c.execute('select guid,name from bot'))
    have = {g for g, in c.execute('select distinct guid from event where run_id=? and guid is not null', (run,))}
    P = collections.defaultdict(dict)
    for g, x in n.items():
        if x[:4] in SP and g in have and (not only or x[-2:] in only): P[x[-2:]][g] = SP[x[:4]]
    out = []
    casts = collections.defaultdict(list)
    for t, p in c.execute("select t,payload from event where run_id=? and feature='timeline' and type='enemy_cast_begin'", (run,)):
        d = json.loads(p); casts[d['instance_id'], d['caster_guid']].append((t, d))
    for s, M in sorted(P.items()):
        q = ','.join(map(str, M)); tank = next(g for g, m in M.items() if m == 'Brew')
        lv = c.execute(f"select json_extract(payload,'$.level') from event where run_id=? and guid in({q}) and feature='run' and type='keystone' and json_extract(payload,'$.level')>1 limit 1", (run,)).fetchone()
        inst = [r[0] for r in c.execute(f"select distinct json_extract(payload,'$.instance_id') from event where run_id=? and guid in({q}) and feature='run' and type='keystone'", (run,)) if r[0]]
        eng = collections.OrderedDict()
        for t, p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and feature='pull' and type='engaged' order by t", (run,)):
            d = json.loads(p); eng.setdefault(d['guid'], (t, d))
        for u, (tg, d0) in eng.items():
            if d0['entry'] != AV: continue
            low = d0['guid'] if isinstance(d0['guid'], int) else int(str(d0['guid']).split('-')[-1], 16)
            hexu = '%010X' % low
            f = dict(set=st, s=s, lv=lv[0] if lv else 0, spawn=d0.get('spawn_id'), tg=tg, M=M, tank=tank, drawn=[((t - tg) / 1000, KIND.get(d['entry'], d.get('name'))) for g, (t, d) in eng.items() if -60000 < t - tg < 60000])
            ev = c.execute(f"select t,guid,x,y,feature,type,payload from event where run_id=? and guid in({q}) and t between ? and ? order by t,id", (run, tg - 60000, tg + 150000)).fetchall()
            pos = {g: Pos([(t, x, y) for t, gg, x, y, *_ in ev if gg == g and x]) for g in M}
            f['taken'] = []; f['done'] = []; f['deaths'] = []; f['wipe'] = None; f['casts'] = []; f['hp'] = collections.defaultdict(list); f['chain'] = []; f['ev'] = []; end = None
            for t, g, x, y, fe, ty, p in ev:
                sec = (t - tg) / 1000
                if fe == 'steer' or fe == 'metrics': continue
                d = json.loads(p)
                if fe == 'damage' and ty == 'taken':
                    f['taken'].append((sec, M[g], d['source_entry'], d['spell'], d['health_removed'] + d.get('overkill', 0), d.get('absorbed', 0), d['hp'], d['max_hp'], bool(d.get('killed')), d.get('source_guid') or ''))
                    f['hp'][M[g]].append((sec, 100 * d['hp'] / d['max_hp']))
                elif fe == 'heal' and ty == 'done':
                    m = next((v for gg, v in M.items() if n[gg] == d.get('target')), None)
                    if m and d.get('target_max_hp'): f['hp'][m].append((sec, 100 * d['target_hp'] / d['target_max_hp']))
                elif fe == 'damage' and ty in ('done', 'white', 'pet_white'):
                    f['done'].append((sec, M[g], d.get('target_guid') or '', d.get('target_entry'), d.get('amount', 0), bool(d.get('killed')), d.get('spell_name') or d.get('spell') or 0))
                    if (d.get('target_guid') or '').endswith(hexu) and d.get('killed'): end = sec
                elif fe == 'death' and ty == 'died': f['deaths'].append((sec, M[g]))
                elif fe == 'wipe' and ty == 'wipe' and sec > 0 and f['wipe'] is None: f['wipe'] = sec
                elif (fe, ty) in (('cooldown', 'cast'), ('rotation', 'cast_verified')): f['casts'].append((sec, M[g], d.get('spell'), d.get('spell_name') or d.get('name')))
                elif (fe, ty) == ('pull', 'chain'): f['chain'].append((sec, d))
                else: f['ev'].append((sec, M[g], fe, ty, d))
            f['end'] = end
            f['pos'] = lambda g, sec, pos=pos, tg=tg: pos[g].at(tg + sec * 1000)
            f['ecasts'] = [((t - tg) / 1000, d['spell'], (d['caster_x'], d['caster_y']), d) for i in inst for t, d in casts.get((i, low), []) if -2000 < t - tg < 150000 and not (f['wipe'] and (t - tg) / 1000 > f['wipe'] + 5)]
            # tomb volleys: one a Glacial Tomb cast; each member's tomb from the summon (strikes) to its last periodic hit
            vol = []
            for t, sp, xy, d in f['ecasts']:
                if sp != TOMBC: continue
                land = t + 2.0; held = {}
                for r in f['taken']:
                    if r[3] == TOMB and land < r[0] < land + 17: held[r[1]] = r[0] - land
                vol.append(dict(land=land, xy=xy, held=held))
            f['vol'] = vol; out.append(f)
    return out
def dist(a, b): return math.dist(a, b) if a and b else float('nan')
def tomb_strikes(f, v, nxt):
    """tombs struck in the volley: target guid -> [first strike, last strike, killed, {member: damage}]"""
    T = collections.OrderedDict()
    for r in f['done']:
        if r[3] == TOMBN and v['land'] - .3 <= r[0] < min(v['land'] + 17, nxt):
            x = T.setdefault(r[2], [r[0] - v['land'], 0, False, collections.Counter()]); x[1] = r[0] - v['land']; x[2] |= r[5]; x[3][r[1]] += r[4]
    return T
def show(f):
    B = {m: g for g, m in f['M'].items()}; tank = f['tank']
    ln = f"{f['set']} {f['s']} +{f['lv']} spawn {f['spawn']} | end {f['end'] and round(f['end'])} wipe {f['wipe'] and round(f['wipe'])} deaths {[(round(a), b) for a, b in f['deaths'] if a > -5]}"
    print(ln); at = lambda m, t: f['pos'](B[m], t)
    yd = lambda t: {m: round(dist(at(m, t), at('Brew', t))) for m in B if m != 'Brew'}
    print('  drawn', ' '.join(f'{a:+.0f}:{b}' for a, b in f['drawn'] if a > -45), '| yd from the tank at the tag', yd(0))
    nx = [v['land'] for v in f['vol']][1:] + [1e9]
    for v, z in zip(f['vol'], nx):
        t = v['land']; T = tomb_strikes(f, v, z)
        print(f"  TOMB lands {t:.1f}: held {({m: round(x, 1) for m, x in v['held'].items()})} yd {yd(t)} Avatar-tank {dist(v['xy'], at('Brew', t)):.0f} | tank hp {hpat(f, 'Brew', t):.0f}")
        for u, x in T.items():
            if sum(x[3].values()): print(f"      tomb first {x[0]:.1f} last {x[1]:.1f}{' broken' if x[2] else ''} {({m: round(a / 1e3) for m, a in x[3].most_common()})}")
    for t, sp, xy, d in f['ecasts']:
        if sp != PULV: continue
        hit = [(r[1], f"{100 * (r[4] + r[5]) / r[7]:.0f}%", f"-> {100 * r[6] / r[7]:.0f}", 'KILLED' if r[8] else '') for r in f['taken'] if r[3] == PULV and t < r[0] < t + 7]
        print(f"  PULVERIZE begins {t:.1f}, yd from the Avatar at its end {({m: round(dist(at(m, t + 4), xy)) for m in B})} hits {hit}")
    dd = [d for d in f['deaths'] if d[0] > -8]
    if dd:
        t, m = dd[0]; mx = collections.Counter()
        for r in f['taken']:
            if r[1] == m and t - 8 <= r[0] <= t + .1: mx[KIND.get(r[2], r[2]), r[3]] += 100 * (r[4]) / r[7]
        print(f"  first death {m} at {t:.1f}: last 8 s", [(k, round(x)) for k, x in mx.most_common(6)], 'hp', [f'{a - t:.0f}:{b:.0f}' for a, b in thin(f['hp'][m], t - 10, t)])
def thin(rows, a, z):
    o = []
    for r in rows:
        if a <= r[0] <= z and (not o or r[0] - o[-1][0] > .9): o.append(r)
    return o
def hpat(f, m, t):
    v = [b for a, b in f['hp'][m] if a <= t]; return v[-1] if v else 100
if __name__ == '__main__':
    for f in fights(sys.argv[1], sys.argv[2:]): show(f)
