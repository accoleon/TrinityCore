#!/usr/bin/env python3
"""Magma Totems by where they stood in the key: before the Totemcallers' fight or elsewhere; strikes, life, who struck. And Volatile Totems by the order in
which the three fell. FILE"""
import sqlite3,sys,collections as C,statistics as S
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
st={i:(s,r) for i,s,r in d.execute('select instance_id,started_ms,route from keystone_run')}
def q(v): v=sorted(v); n=len(v); return '-' if not n else '%.2f/%.2f/%.2f n%d'%(v[int(.1*(n-1))],S.median(v),v[int(.9*(n-1))],n)
for e,sp,lead in ((248666,1246825,420),(272074,1309931,2500)):
    U='(select id from unit where entry=%d)'%e; T=C.defaultdict(lambda:dict(d=[],h=[],s=None))
    for i,u,t in d.execute(f'select instance_id,target,t from damage_done where amount>0 and target in {U}'): T[i,u]['d'].append(t)
    for i,u,t in d.execute('select instance_id,source,t from damage_taken where spell=?',(sp,)): T[i,u]['h'].append(t)
    for i,u,t in d.execute(f'select instance_id,unit,min(t) from creature_sample where unit in {U} group by 1,2'): T[i,u]['s']=t
    W=C.defaultdict(list)
    for (i,u),x in T.items():
        a=min(x['d']+([min(x['h'])-lead] if x['h'] else [])+([x['s']] if x['s'] else [])); W[i].append((a,(max(x['d'])-a)/1e3 if x['d'] else None,len(x['h'])))
    print(e,'life',q([l for w in W.values() for _,l,_ in w if l is not None]),'strikes mean %.2f'%S.mean([h for w in W.values() for *_,h in w]))
    for i in sorted(W): print('  ',i,st[i][1],[(round((a-st[i][0])/1e3),l and round(l,1),h) for a,l,h in sorted(W[i],key=lambda z:z[0])])
    if e==272074:
        R=C.defaultdict(list)
        for w in W.values():
            g=[]
            for z in sorted(w,key=lambda z:z[0]):
                if g and z[0]-g[-1][0]>8000:
                    for r,y in enumerate(sorted(y[1] for y in g if y[1])): R[r].append(y)
                    g=[]
                g.append(z)
            for r,y in enumerate(sorted(y[1] for y in g if y[1])): R[r].append(y)
        print('   life by order of death',{r+1:q(v) for r,v in R.items()})
