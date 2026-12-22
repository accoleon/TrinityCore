"""farwhy.py SET...: the Avatar fights whose first tombs find the second nearest dealer over 10 yd from the tank: the gather's chain rows from the tag to the
tomb, the tank's and the dealers' yards from the tank each second, and what the dealers' walks were for."""
from afights import *
for s in sys.argv[1:]:
    db, run = SETS[s]; c = sqlite3.connect(f'file:{RAW}{db}.sqlite?mode=ro', uri=True); run = run or c.execute('select max(run_id) from event').fetchone()[0]
    for f in fights(s):
        if not f['vol']: continue
        B = {m: g for g, m in f['M'].items()}; v = f['vol'][0]['land']; D = ('Feral', 'Arms', 'Outlaw'); y = sorted(x for x in (dist(f['pos'](B[m], v), f['pos'](B['Brew'], v)) for m in D) if x == x)
        if len(y) < 2 or y[1] <= 10: continue
        print(f"{s} {f['s']} +{f['lv']} pull {20 if str(f['spawn']).endswith('65') else 21} tomb {v:.0f}")
        for t in range(-2, int(v) + 1, 2): print(f"   {t:+d}", 'tank moved', round(dist(f['pos'](B['Brew'], t), f['pos'](B['Brew'], t - 2))), {m: round(dist(f['pos'](B[m], t), f['pos'](B['Brew'], t))) for m in D if dist(f['pos'](B[m], t), f['pos'](B['Brew'], t)) == dist(f['pos'](B[m], t), f['pos'](B['Brew'], t))}, end=';')
        print(); o = []
        for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' and t between ? and ? order by t", (run, B['Brew'], f['tg'] - 1500, f['tg'] + v * 1000)):
            p = json.loads(p); o.append(f"{(t - f['tg']) / 1000:+.0f} {p.get('result')}{' ' + p['why'] if 'why' in p else ''}{' %dyd' % p['members_yd'] if 'members_yd' in p else ''}")
        print('   chain:', ', '.join(o)); q = ','.join(str(B[m]) for m in D if m in B); k = collections.Counter()
        for g, ft, ty, p in c.execute(f"select guid,feature,type,payload from event where run_id=? and guid in({q}) and t between ? and ? ", (run, f['tg'] + 1000, f['tg'] + v * 1000)):
            p = json.loads(p); w = p.get('why') or p.get('reason') or p.get('what') or p.get('result')
            if ft not in ('damage', 'cast', 'resource', 'aura', 'heal') and ty not in ('hit', 'taken', 'sample', 'done'): k[f['M'][g][:2], ft, ty, str(w)[:22]] += 1
        print('   ', ' '.join(f"{'/'.join(a)}:{n}" for a, n in k.most_common(16)))
