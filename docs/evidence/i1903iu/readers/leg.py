"""leg.py SET SUFFIX: the pull rows of the party from 40 s before to 14 s after the tag of the Avatar of route pull 21, with every member's yards from the tank each 3 s."""
from afights import *
s, x = sys.argv[1:3]; db, run = SETS[s]; c = sqlite3.connect(f'file:{RAW}{db}.sqlite?mode=ro', uri=True); run = run or c.execute('select max(run_id) from event').fetchone()[0]
f = [f for f in fights(s) if f['s'] == x and str(f['spawn']).endswith('86')][0]; B = {m: g for g, m in f['M'].items()}; t0 = f['tg']; q = ','.join(map(str, B.values()))
if t0 < 1e7: print('tag', t0)
last = None
for t in range(-40, 15, 3):
    P = {m: f['pos'](g, t) for m, g in B.items()}; print(f'  at {t:+d}: tank', tuple(round(v) for v in P['Brew'][:2]), {m: round(dist(p, P['Brew'])) for m, p in P.items() if m != 'Brew' and dist(p, P['Brew']) == dist(p, P['Brew'])})
for t, g, ty, p in c.execute(f"select t,guid,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='pull' and type not in('engaged','capacity') order by t", (run, t0 - 40000, t0 + 14000)):
    p = json.loads(p); k = (ty, p.get('result')); [p.pop(z, None) for z in ('group', 'instance_id')]
    if k == last and ty != 'chain': continue
    last = k; print(f"{(t - t0) / 1000:+.1f} {f['M'][g]} {ty} {json.dumps(p)[:230]}")
