# each tomb volley that holds the tank: second it is free (last 1241464 tick after landing + 2), Pulverize hit on the tank, and each tomb struck: first strike, last strike, by whom (first strike s, M damage)
import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903ho/work/readers')
from common import *
allf=[]
for P in parties():
    d=P.ev("feature='damage' and type in('done','white') and json_extract(payload,'$.target') like '%Tomb%'"); by=collections.defaultdict(list)
    for r in d: by[r[5].get('target_guid')].append(r)
    tk=P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1241464"); pv=[r[0] for r in P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1240280") if r[1]==P.tank]
    vol=[]
    for r in tk:
        if vol and r[0]-vol[-1][0]<9000: vol[-1][1].setdefault(r[1],[]).append(r[0])
        else: vol.append((r[0],{r[1]:[r[0]]}))
    for t1,m in vol:
        t0=t1-2000
        if P.tank not in m: continue
        free=(max(m[P.tank])-t0)/1000; hit=any(0<p-t0<11000 for p in pv); allf.append((free,hit,len(m)))
        if not hit: continue
        s=[]
        for gid,rs in by.items():
            if not(t0-500<rs[0][0]<t0+9000): continue
            c=collections.Counter(); f={}
            for r in rs: n=P.names[r[1]][:4]; c[n]+=r[5].get('damage') or r[5].get('amount') or 0; f.setdefault(n,round((r[0]-t0)/1000,1))
            s.append(f"[{(rs[0][0]-t0)/1000:.1f}-{(rs[-1][0]-t0)/1000:.1f} "+' '.join(f'{n}@{f[n]}:{c[n]/1e6:.1f}' for n in c)+']')
        print(P.suf,round((t0-P.o)/1000),'tank last tick',free,'others',{P.names[g][:4]:round((max(x)-t0)/1000) for g,x in m.items() if g!=P.tank},' '.join(s))
print('volleys holding the tank',len(allf),'tank hit',sum(h for _,h,_ in allf),'last tick median',sorted(f for f,_,_ in allf)[len(allf)//2],'not hit max',max([f for f,h,_ in allf if not h] or [0]))
