# per volley that holds the tank: distance of each living member to the tank when it lands, seconds until the first strike of another member on the tank's tomb
# (the tomb the tank strikes most), last strike on it, and whether Pulverize hit the tank. Summary by number of dealers within 6 yd.
import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903hz/work/readers')
from common import *
out=[]
for P in parties():
    d=P.ev("feature='damage' and type in('done','white') and json_extract(payload,'$.target') like '%Tomb%'"); by=collections.defaultdict(list)
    for r in d: by[r[5].get('target_guid')].append(r)
    tk=P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1241464"); pv=[r[0] for r in P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1240280") if r[1]==P.tank]
    pos=collections.defaultdict(list)
    for t,g,x,y in P.c.execute(f"select t,guid,x,y from event where run_id=? and guid in({P.q}) and t between ? and ? and x is not null order by t",(P.run,P.o,P.e)): pos[g].append((t,x,y))
    def at(g,t):
        a=pos[g]; i=bisect.bisect(a,(t,1e9,0))-1; return a[i][1:] if i>=0 else None
    vol=[]
    for r in tk:
        if vol and r[0]-vol[-1][0]<9000: vol[-1][1].setdefault(r[1],[]).append(r[0])
        else: vol.append((r[0],{r[1]:[r[0]]}))
    for t1,m in vol:
        t0=t1-2000
        if P.tank not in m: continue
        tp=at(P.tank,t0+300)
        yd={P.names[g][:4]:round(((at(g,t0+300)[0]-tp[0])**2+(at(g,t0+300)[1]-tp[1])**2)**.5) for g in P.m if g!=P.tank and at(g,t0+300)}
        best=None
        for gid,rs in by.items():
            if not(t0-500<rs[0][0]<t0+4000): continue
            own=sum((r[5].get('damage') or r[5].get('amount') or 0) for r in rs if r[1]==P.tank); 
            if own and (best is None or own>best[0]): best=(own,rs)
        help_=min([(r[0]-t0)/1000 for r in best[1] if r[1]!=P.tank] or [99]) if best else 99
        last=(max(r[0] for r in best[1])-t0)/1000 if best else 0
        near=sum(v<=6 for k,v in yd.items() if k!='Kuko'); out.append((near,round((max(m[P.tank])-t0)/1000),any(0<p-t0<11000 for p in pv),P.suf,round((t0-P.o)/1000),yd,round(help_,1),round(last,1)))
C=collections.defaultdict(list)
for o in out: C[o[0]].append(o)
for n in sorted(C): v=C[n]; print('dealers within 6 yd of the tank',n,': volleys',len(v),'tank hit',sum(o[2] for o in v),'last tick median',sorted(o[1] for o in v)[len(v)//2],'first help median',sorted(o[6] for o in v)[len(v)//2])
for o in out:
    if o[2]: print('  hit',*o[3:],'last tick',o[1])
