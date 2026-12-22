"""decision.py SET...: every capacity decision that takes creatures of route pulls 18 to 21: creatures chosen, projected seconds, summoned creatures and chance, and its outcome."""
from afights import *
for s in sys.argv[1:]:
    db, run = SETS[s]; c = sqlite3.connect(f'file:{RAW}{db}.sqlite?mode=ro', uri=True); run = run or c.execute('select max(run_id) from event').fetchone()[0]; dec = {}; lv = {}; T = collections.defaultdict(list)
    for p, in c.execute("select payload from event where run_id=? and subsystem='Group' and ((feature='pull' and type='capacity') or (feature='run' and type='keystone')) order by id", (run,)):
        p = json.loads(p); g = p.get('group')
        if p.get('level'): lv.setdefault(g, p['level'])
        if p.get('result') == 'decide': dec[g, p['seq']] = p
        if p.get('result') == 'outcome' and (g, p['seq']) in dec:
            d = dec[g, p['seq']]; r = sorted({int(float(x)) for x in d['route_pulls'].split(',') if x}); 
            if not any(18 <= x <= 21 for x in r): continue
            T[lv.get(g), r[0]].append((d['chosen'], round(p['fight_s']), round(d['proj_kill_s']), d.get('proj_summoned', 0), round(d.get('proj_death_chance', -1), 2), p['outcome']))
    for k, v in sorted(T.items()): print(s, f'+{k[0]} pull {k[1]}: gathers {len(v)}, {dict(collections.Counter(x[5] for x in v))}; creatures, seconds, projected seconds, summoned, chance:', ' '.join(f'{a}/{b}/{c_}/{d}/{e}{"" if o == "kill" else ":" + o}' for a, b, c_, d, e, o in v))
