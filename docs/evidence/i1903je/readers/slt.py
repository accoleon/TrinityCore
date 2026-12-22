"""slt.py: every Spirit Link cast (controller.order fired): did its aura reach anyone, the totems cast in the 40 s before, creatures near"""
import sys; sys.path.insert(0,'rd')
from common import *
TOT={108280:'HTT',5394:'HST',444995:'Surging',108287:'Proj',192077:'WindRush',192058:'Capac',98008:'SLT',108270:'Bulwark',1267068:'Storm'}
for a in sys.argv[1:]:
    db,run=a.split(','); run=int(run)
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); nm=dict(c.execute('select guid,name from bot'))
    F=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and feature='controller' and type='order' and payload like '%98008%' and payload like '%fired%' order by t",(run,))]
    for t,d in F:
        g=next(g for g,n in nm.items() if n==d['bot'])
        A=[u for u,p in c.execute("select t,payload from event where run_id=? and feature='metrics' and type='aura' and t between ? and ? and payload like '%:98007%' and payload like '%apply%'",(run,t-500,t+6500)) ]
        names={n for n in nm.values() if n.endswith(d['bot'][-2:])}
        L=[]
        for u,f,y,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('cast','cast_verified','cast_unverified') order by t",(run,g,t-35000,t+7000)):
            q=json.loads(p); s=q.get('spell')
            try: s=int(s)
            except: continue
            if s in TOT: L.append(f"{(u-t)/1000:.1f}{TOT[s]}:{f[0]}.{y[5:]}")
        q=[json.loads(p) for u,p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and feature='rotation' and type='cast_unverified' and payload like '%98008%'",(run,g,t-100,t+3000))]
        print(d['bot'][-2:],t,d.get('reason'),'AURA rows',len(A),'unver',len(q),L)
