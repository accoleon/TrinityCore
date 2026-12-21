#!/usr/bin/env python3
"""Critical strike percent and Devastating Power stacks per spec at the first stand: the auto attack rows (`damage white`:
crit_pct, the 1310414 amount in `auras` over 35 rating a stack) of every member from the tank's first `pull chain stand` row
to +30 s, median per party, then median (min-max) over the parties. A spec with no auto attacks (Restoration) has no row.
usage: crit.py DB RUN --party SFX,..."""
import collections, json, sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
parties = sys.argv[sys.argv.index('--party') + 1].split(',')
SPEC = {'Viadok': 'Brewmaster', 'Tuflashor': 'Feral', 'Tretrarrei': 'Arms', 'Saedraglia': 'Outlaw', 'Kukokarn': 'Restoration'}
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
out = collections.defaultdict(lambda: collections.defaultdict(list))
for sfx in parties:
    tank = c.execute("select guid from bot where name=?", ('Viadok' + sfx,)).fetchone()
    if not tank:
        continue
    st = c.execute("select min(t) from event where guid=? and run_id=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (tank[0], run)).fetchone()[0]
    if not st:
        continue
    for base, spec in SPEC.items():
        g = c.execute("select guid from bot where name=?", (base + sfx,)).fetchone()
        if not g:
            continue
        crit, dp = [], []
        for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='white' and t between ? and ?", (run, g[0], st, st + 30000)):
            d = json.loads(p)
            if 'crit_pct' in d:
                crit.append(d['crit_pct'])
                dp.append(sum(float(a) for s, a in (x.split(':') for x in (d.get('auras') or '').split(',') if ':' in x) if s == '1310414') / 35)
        if crit:
            out[spec]['crit %'].append(statistics.median(crit))
            out[spec]['Devastating Power stacks'].append(statistics.median(dp))
print('spec'.ljust(14) + 'parties  crit % stand+0..30          DP stacks stand+0..30')
for spec in SPEC.values():
    v = out[spec]
    if not v:
        print(spec.ljust(14) + '0')
        continue
    f = lambda xs: f'{statistics.median(xs):.1f} ({min(xs):.1f}-{max(xs):.1f})'
    print(spec.ljust(14) + f"{len(v['crit %']):7d}  {f(v['crit %']):28s} {f(v['Devastating Power stacks'])}")
