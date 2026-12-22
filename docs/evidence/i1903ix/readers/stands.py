"""stands.py RUN BLOCK...: every stretch of 5 s and more without a fight in those blocks (budget.py's): party, second, seconds, class seconds, the tank's yards, the healer's mana at both ends, the rows of the party in it (counted)"""
import sys, budget as B, sqlite3, json, itertools, collections as C, math
import os
run=sys.argv[1]; bl=[int(x) for x in sys.argv[2:]]
db,r,pk={'7':('run7','5','r7-5'),'8':('run8','6','r8-6')}[run]
B.DB,B.RUN,B.PK=f'{B.W}/{db}.sqlite',r,f'{B.W}/pk/{pk}.pkl'
PS=B.load(); c=sqlite3.connect(f'file:{B.DB}?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot'))
K0={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(r,)):
    if json.loads(p)['result']=='running': K0.setdefault(N[g][-2:],t)
tot=C.Counter()
for P in PS:
    t0=K0[P['s']]; M=[g for g,x in N.items() if x[-2:]==P['s']]; q=','.join(map(str,M)); tank=next(g for g in M if N[g].startswith('Viad'))
    mana=sorted(P['f']['mana'])
    for i in bl:
        if not len(B.rng(P,i)) : continue
        for k,g in itertools.groupby(B.rng(P,i),key=lambda s:P['cls'][s]=='fight'):
            g=list(g)
            if k or len(g)<5: continue
            a,b=g[0],g[-1]+1; cl=C.Counter(P['cls'][s] for s in g)
            pos=[(t,x,y) for t,m,x,y in P['f']['pos'] if m=='Brew' and a-1<=t<=b+1]; yd=sum(math.dist(p[1:],n[1:]) for p,n in zip(pos,pos[1:]))
            R=C.Counter(); why=[]
            for t,gu,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t between ? and ? and feature in ('pull','lead','recovery','gate','wipe','boon','way','hold') order by t",(r,t0+(a-.5)*1000,t0+b*1000)):
                d=json.loads(p); w=d.get('result') or d.get('phase') or d.get('state') or ''
                if ty in('stand_pack','route_skip','stats','move_refused','engaged','patrol_first_refused','sight','capacity','kill','target_damage','stand','approach_point','melee_gate','power','area_hit','add','patrol_stand','prepull_spot','round'): 
                    if ty not in('patrol_stand',): continue
                R[f'{ty}:{w}']+=1
                if ty in('healer_hold',) and w=='held': why.append(d.get('waiting'))
                if ty=='regroup' and w in('holding',): why.append(d.get('why'))
                if ty=='patrol_wait': why.append(f"patrol {w} {d.get('name') or d.get('entry')} {d.get('why') or ''} {d.get('seconds') or ''}")
                if ty=='patrol_stand' and len(why)<6: why.append(f"pst {w} {d.get('why') or ''} {d.get('entry') or d.get('name') or ''}")
                if ty=='move_refused' : why.append(str(d)[:80])
            m0=next((v for t,v in reversed(mana) if t<=a+1 and v is not None),None); m1=next((v for t,v in mana if t>=b-1 and v is not None),None)
            print(f"{P['s']} +{P['lv']} b{i} {a:5d} {b-a:3d}s tank {yd:3.0f}yd {dict(cl)} mana {m0 or 0:.0f}->{m1 or 0:.0f} at {tuple(round(v) for v in pos[-1][1:]) if pos else ''} | {dict(R.most_common(9))} | {'; '.join(str(w) for w in why[:6])}"[:560])
