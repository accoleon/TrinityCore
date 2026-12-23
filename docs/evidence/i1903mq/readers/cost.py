"""cost.py DB:RUN ...: what a turn costs: a dealer's verified casts and damage in the 2 s after an order on another creature (Spirit of Hunger, Starvation Effigy) while
the one left lives, against the same dealer's mean over 2 s of every other time it holds such an order for longer than 2 s."""
import sys,sqlite3,json,collections as C,statistics as S,bisect
sys.path.insert(0,__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../i1903mp/readers')); from orders import load
for a in sys.argv[1:]:
    path,runs=a.split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True); n,O=load(a)
    spec=dict(db.execute('select guid,max(spec) from encounter_player where spec>0 group by 1'))
    cs=C.defaultdict(list); dm=C.defaultdict(lambda:([],[0]))
    for r,t,g in db.execute(f"select run_id,t,guid from event where run_id in ({runs}) and map=2825 and feature='rotation' and type='cast_verified' order by t"): cs[r,g].append(t)
    for r,t,g,p in db.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and map=2825 and subsystem='Combat' and feature='damage' and type='done' order by t"):
        x=dm[r,g]; x[0].append(t); x[1].append(x[1][-1]+json.loads(p)['amount'])
    cnt=lambda k,lo,hi: bisect.bisect_left(cs[k],hi)-bisect.bisect_left(cs[k],lo)
    dmg=lambda k,lo,hi: dm[k][1][bisect.bisect_left(dm[k][0],hi)]-dm[k][1][bisect.bisect_left(dm[k][0],lo)]
    seq=C.defaultdict(list)
    for o in O:
        if o['entry'] in(245855,245567) and o['role']=='focus' and o['end']: seq[o['run'],o['bot']].append(o)
    T=[];tot=C.defaultdict(list)
    for k,v in seq.items():
        if spec.get(k[1]) not in(71,261,262,260,103): continue
        v.sort(key=lambda o:o['t0']); base=[]
        for o in v:
            t=o['t0']+2000
            while t+2000<=o['end']: base.append((cnt(k,t,t+2000),dmg(k,t,t+2000))); t+=2000
        if len(base)<5: continue
        bc=S.mean(x[0] for x in base); bd=S.mean(x[1] for x in base)
        for x,y in zip(v,v[1:]):
            if 0<=y['t0']-x['end']<=100 and x['reason']=='other_order' and x['guid']!=y['guid'] and y['end']-y['t0']>=1000: tot[spec[k[1]]].append((cnt(k,y['t0'],y['t0']+2000)-bc,dmg(k,y['t0'],y['t0']+2000)-bd,bd,bc))
    print(n)
    al=[x for v in tot.values() for x in v]
    for s,v in list(tot.items())+[('all',al)]: print('  ',s,'turns',len(v),'casts in 2 s %.2f against %.2f'%(S.mean(x[0]+x[3] for x in v),S.mean(x[3] for x in v)),'damage %.0fk against %.0fk'%(S.mean(x[1]+x[2] for x in v)/1e3,S.mean(x[2] for x in v)/1e3))
