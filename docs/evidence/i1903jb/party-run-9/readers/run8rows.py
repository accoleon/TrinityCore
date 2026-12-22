"""run8rows.py DB:RUN: per party, the rows of i1903ih/ip/io/in that the run-7 readers lack: members' yards from the tank at the first stand (+0/+5/+10), Starvation Effigy place steps
between stand_pack rows (nearest earlier Effigy within 6 yd), route pull 5 dead (s from the key), gate.use rows by result and spawn, gates done."""
import sys, json, math, csv, sqlite3, collections as C, statistics as st
from pathlib import Path
db, R = sys.argv[1].rsplit(':', 1); R = int(R)
T = Path('/home/accoleon/wowmidnight/stacks/active/i1903jb/tree/docs/evidence')
PULL5 = {int(r['spawn_id']) for r in csv.DictReader(open(T / 'i1903ip/readers/route-pulls.tsv'), delimiter='\t') if r['difficulty_id'] == '8' and r['pull'] == '5'}
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); n = dict(c.execute('select guid,name from bot')); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d['result'] == 'running' and g in n: K.setdefault(n[g][-2:], (t, d['level']))
SP = {'Viad': 'tank', 'Kuko': 'healer', 'Tufl': 'Feral', 'Tret': 'Arms', 'Saed': 'Outlaw'}
med = lambda v: round(st.median(v), 1) if v else None
A = C.defaultdict(list)
for s in sorted(K):
    t0, lv = K[s]; M = {g: SP[x[:4]] for g, x in n.items() if x[-2:] == s and x[:4] in SP}; q = ','.join(map(str, M))
    ev = [(t, g, f + '.' + y, json.loads(p), x, yy) for t, g, f, y, x, yy, p in c.execute(f"select t,guid,feature,type,x,y,payload from event where run_id=? and guid in ({q}) and t>=? and t<=? order by t,id", (R, t0, t0 + 2500000))]
    ch = [(t, d) for t, g, k, d, x, y in ev if k == 'pull.chain']
    first = next((d['chain'] for t, d in ch if d['result'] == 'stand'), None)
    S = next((t for t, d in ch if d.get('chain') == first and d['result'] == 'collapse_begin'), None) or next((t for t, d in ch if d.get('chain') == first and d['result'] == 'stand'), None)
    yards = []; heal = []
    for off in (0, 5, 10):
        at = {}
        for t, g, k, d, x, y in ev:
            u = (t - S) / 1000 - off
            if x and abs(u) <= 1.5 and (M[g] not in at or abs(u) < at[M[g]][0]): at[M[g]] = (abs(u), x, y)
        ds = {m: math.dist(v[1:], at['tank'][1:]) for m, v in at.items() if m != 'tank' and 'tank' in at}
        yards.append(med(list(ds.values()))); heal.append(round(ds['healer'], 1) if 'healer' in ds else None)
        if ds: A['m', lv, off].append(yards[-1])
        if 'healer' in ds: A['h', lv, off].append(heal[-1])
    last = []; mv = []
    for t, g, k, d, x, y in ev:
        if k != 'pull.stand_pack' or M[g] != 'tank': continue
        now = [(float(u.split(':')[1]), float(u.split(':')[2])) for u in d['units'].split(';') if u and u.split(':')[0] == '245567']
        for a in now:
            near = [math.dist(a, b) for b in last]
            if near and min(near) < 6: mv.append(min(near))
        last = now
    dead = set(); t5 = None
    for t, g, k, d, x, y in ev:
        if k == 'pull.kill' and d.get('spawn_id') in PULL5:
            dead.add(d['spawn_id'])
            if dead == PULL5 and t5 is None: t5 = round((t - t0) / 1000)
    gate = C.Counter(d.get('result') for t, g, k, d, x, y in ev if k == 'gate.use')
    res = C.Counter(k + ':' + str(d.get('result')) for t, g, k, d, x, y in ev if k.startswith('gate.'))
    A['p5', lv].append(t5); A['mv', lv] += mv
    print(f"{s} +{lv}: members' yards at first stand +0/+5/+10 {yards} healer {heal}; effigy steps {len(mv)} over 0.5 yd {sum(m > .5 for m in mv)}; pull 5 dead {t5}; gate {dict(res)}")
for lv in (20, 24):
    print(f"+{lv}: members' median {[med(A['m', lv, o]) for o in (0, 5, 10)]} healer {[med(A['h', lv, o]) for o in (0, 5, 10)]}; effigy steps {len(A['mv', lv])} over 0.5 yd {sum(m > .5 for m in A['mv', lv])}; pull 5 dead median {med([v for v in A['p5', lv] if v is not None])} ({sum(v is not None for v in A['p5', lv])} parties) {sorted(v for v in A['p5', lv] if v is not None)}")
