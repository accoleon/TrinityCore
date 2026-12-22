"""walkon.py SET...: each Avatar fight by whether the tank walked on to a creature more than 30 yd away after the Avatar was tagged and before the first Glacial
Tomb (a chain `target` row, `jail_go` with the jailer fighting), beside the yards of the second nearest dealer at the first tomb, the tank hit by the first Pulverize, wipes."""
from afights import *
tot = collections.Counter()
for s in sys.argv[1:]:
    db, run = SETS[s]; c = sqlite3.connect(f'file:{RAW}{db}.sqlite?mode=ro', uri=True); run = run or c.execute('select max(run_id) from event').fetchone()[0]
    for f in fights(s):
        if not f['vol']: continue
        B = {m: g for g, m in f['M'].items()}; v = f['vol'][0]['land']; y = sorted(x for x in (dist(f['pos'](B[m], v), f['pos'](B['Brew'], v)) for m in ('Feral', 'Arms', 'Outlaw')) if x == x)
        go = [json.loads(p) for p, in c.execute("select payload from event where run_id=? and guid=? and feature='pull' and type='chain' and t between ? and ? order by t", (run, B['Brew'], f['tg'] - 1000, f['tg'] + v * 1000))]
        on = next(((p['name'], round(p['distance'])) for p in go if p.get('result') == 'target' and p.get('distance', 0) > 30 and p.get('entry') != 241869 and any(q.get('result') in ('jail_go',) and q.get('jailer_fights') for q in go)), None)
        P = [t for t, sp, *_ in f['ecasts'] if sp == PULV]; th = bool(P) and any(r[3] == PULV and r[1] == 'Brew' and P[0] < r[0] < P[0] + 5 for r in f['taken'])
        k = 'walked on' if on else 'stood'; tot[k, 'fights'] += 1; tot[k, 'dealers over 10 yd'] += len(y) > 1 and y[1] > 10; tot[k, 'tank hit'] += th; tot[k, 'wipe'] += bool(f['wipe'])
        if on: print(f"{s} {f['s']} +{f['lv']} pull {20 if str(f['spawn']).endswith('65') else 21}: on to {on}, dealers {[round(a) for a in y]}, tank hit {th}, wipe {f['wipe'] and round(f['wipe'])}")
print({' '.join(k): n for k, n in sorted(tot.items())})
