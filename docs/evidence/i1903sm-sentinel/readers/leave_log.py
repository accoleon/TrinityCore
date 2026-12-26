"""leave_log.py: after each Raging Squall cast's begin, the seconds until the logged boss stands 10 yd from where it stood, and the tank's yards from its own place 2, 4, 6 s after"""
from lg import load,RUNS
from gt_log import fight
from cyc_log import *
import statistics as S
A=[]
for r in RUNS:
    o=load(r); f=fight(o)
    if not f: continue
    a,e=f; P=tracks(o,a,e); ev=o['ev']
    boss=next(k for k in P if 'Sentinel of Winter' in str(npc(o,k[0]))); tank=next(g for g in o['pl'] if o['pl'][g]['role']=='tank')
    for s in [x['s'] for x in ev['CastsEnemies'] if x['abilityGameID']==1235623 and x['type']=='begincast' and a<=x['s']<=e-20]:
        p=at(P[boss],s); t=at(P[(tank,None)],s)
        lv=next((i/4 for i in range(0,100) if (ds(at(P[boss],s+i/4),p) or 0)>10),None)
        tk=[n1(ds(at(P[(tank,None)],s+k),t)) for k in(2,3,4,6,8)]
        A.append((lv,p)); print(r,'+%d'%RUNS[r],'%.0f'%(s-a),'boss',fm(p),'tank',fm(t),'boss 10 yd off after',lv,'tank yd at 2 3 4 6 8 s',tk)
v=sorted(x[0] for x in A if x[0] is not None); print('median',S.median(v),'p90',v[int(.9*len(v))],'n',len(A),'never',sum(x[0] is None for x in A))
