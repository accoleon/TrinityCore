"""effigy.py LABEL=ARCHIVE.sqlite ...: our keys only, from the first pull to the second gather's end: the kill-first creatures' life, the casts they finished,
deaths, falls, lengths, damage, threat turns and why a dealer was off a kill-first creature. One line a key, then a table over the sets."""
import sys, sqlite3, json
from collections import Counter, defaultdict
from statistics import median, mean
KILL = {245567: 'Starvation Effigy', 272074: 'Volatile Totem', 248666: 'Magma Totem', 246591: 'Glacial Tomb', 244759: 'Fractured Shivercore', 241911: 'Terra Rumbler'}
SPIRIT, HUNGER = 245855, 1238801
sets = {}
for arg in sys.argv[1:]:
    label, _, path = arg.partition('=')
    c = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
    q = lambda s, *p: c.execute(s, p).fetchall()
    unit = {i: e for i, e in q('select id,entry from unit')}
    keys = []
    for kid, run, inst, st in q('select id,run_id,instance_id,started_ms from keystone_run order by id'):
        mem = {g: (n, r) for g, n, r in q('select guid,name,role from keystone_member where keystone_run=?', kid)}
        G = ','.join(map(str, mem))
        pulls = [(t, json.loads(p)) for t, p in q("select t,payload from event_row where instance_id=? and run_id=? and feature='pull' and type='pull' and t>=? order by t", inst, run, st - 5000)]
        first = lambda res, n=None: next((t for t, d in pulls if d.get('result') == res and (n is None or d.get('pull_n') == n)), None)
        b, b2, e1, e2 = first('pulling'), first('pulling', 2), first('cleared', 1), first('cleared', 2)
        if not b:
            continue
        hi = e2 or b + 400000
        w = (run, b, hi)
        x = dict(name=next(iter(mem.values()))[0][-2:], total=(e2 - b) / 1000 if e2 else None, g2=(e2 - b2) / 1000 if e2 and b2 else None)
        x['deaths'] = q(f'select count(*) from damage_taken where killed=1 and guid in ({G}) and run_id=? and t between ? and ?', *w)[0][0]
        x['dps'] = q(f'select sum(amount) from damage_done where guid in ({G}) and run_id=? and t between ? and ?', *w)[0][0] / (hi - b) / 1000
        x['life'] = defaultdict(list)
        for u, a, z, hp in q('select unit,begin_ms,end_ms,end_hp from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ?', run, inst, b, hi):
            if unit.get(u) in KILL or unit.get(u) == SPIRIT:
                if z:
                    x['life'][unit[u]].append((z - a) / 1000)
        # A cast cut short, by its caster's death too, has an enemy_cast_end row: one without it finished.
        of = lambda kind: {(d['caster_guid'], d['cast_id']) for d in (json.loads(p) for p, in q("select payload from event_row where type=? and json_extract(payload,'$.instance_id')=? and run_id=? and t between ? and ?", kind, inst, run, b, hi + 8000)) if d['spell'] == HUNGER}
        x['hunger'] = len(of('enemy_cast_begin') - of('enemy_cast_end'))
        falls = Counter()
        for g in mem:
            low = {40: False, 25: False}
            for hp, mx in q('select hp,max_hp from member_sample where guid=? and run_id=? and t between ? and ? order by t', g, *w):
                for lim in low:
                    now = bool(mx) and 0 < 100 * hp / mx < lim
                    falls[lim] += now and not low[lim]
                    low[lim] = now
        x['falls'] = falls
        x['turned'] = q(f"select count(*) from event_row where type='threat_turned' and guid in ({G}) and run_id=? and t between ? and ?", *w)[0][0]
        x['off'] = Counter()
        for p, in q("select payload from event_row where type='kill_first_kept_off' and json_extract(payload,'$.instance_id')=? and run_id=? and t between ? and ?", inst, run, b, hi):
            d = json.loads(p)
            x['off'][KILL.get(d['entry'], str(d['entry'])), d['why']] += 1
        keys.append(x)
    sets[label] = keys
for label, keys in sets.items():
    for x in keys:
        e = x['life'][245567]
        print(label, x['name'], 'total', x['total'], 'g2', x['g2'], 'dps', round(x['dps'], 3), 'deaths', x['deaths'], 'effigies', [round(v, 1) for v in e], 'hunger', x['hunger'], '<40', x['falls'][40], '<25', x['falls'][25], 'turned', x['turned'])
def row(name, f):
    print(f'{name:<44}' + ''.join(f'{f(k):>16}' for k in sets.values()))
num = lambda v, s=median: f'{s(v):.2f}' if v else '-'
print(f'\n{"":<44}' + ''.join(f'{l:>16}' for l in sets))
row('keys', lambda K: len(K))
row('first pull to second gather end, s, median', lambda K: num([x['total'] for x in K if x['total']]))
row('second gather, s, median', lambda K: num([x['g2'] for x in K if x['g2']]))
row('party damage, M/s, median', lambda K: num([x['dps'] for x in K]))
row('deaths', lambda K: sum(x['deaths'] for x in K))
for e, n in list(KILL.items()) + [(SPIRIT, 'Spirit of Hunger')]:
    row(f'{n}: seen', lambda K: sum(len(x['life'][e]) for x in K))
    row(f'{n}: life s, median', lambda K: num([v for x in K for v in x['life'][e]]))
    row(f'{n}: life s, 90th percentile', lambda K: (lambda v: f'{sorted(v)[int(.9 * (len(v) - 1))]:.2f}' if v else '-')([v for x in K for v in x['life'][e]]))
row('Insatiable Hunger finished, a key', lambda K: num([x['hunger'] for x in K], mean))
row('Insatiable Hunger finished, an effigy', lambda K: f"{sum(x['hunger'] for x in K) / max(1, sum(len(x['life'][245567]) for x in K)):.3f}")
row('falls below 40 %, a key', lambda K: num([x['falls'][40] for x in K], mean))
row('falls below 25 %, a key', lambda K: num([x['falls'][25] for x in K], mean))
row('threat turns, a key', lambda K: num([x['turned'] for x in K], mean))
for label, keys in sets.items():
    off = sum((x['off'] for x in keys), Counter())
    if off:
        print(f'\n{label}: kill_first_kept_off rows')
        for (n, why), k in off.most_common():
            print(f'  {n:<22}{why:<22}{k}')
