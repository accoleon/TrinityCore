# ours: Toxic Spores per pull: touches (aura applied / stack), ticks, damage per tick, removals, time from touch to end
from lib import *
import statistics as st
tot=collections.Counter(); amt=collections.Counter(); P=0; ty_=collections.Counter(); fe=collections.Counter(); am=[]
for db in('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        P+=1
        for t,g,ty,d in ev(c,R,nm,a,b,"feature='damage' and type='taken'"):
            if d['spell']==1234846: tot[nm[g][0][:4]]+=1; amt[nm[g][0][:4]]+=d['health_removed']; am.append(d['health_removed']+d.get('absorbed',0))
        q=','.join(str(g) for g in nm)
        for f,ty,n in c.execute(f"select feature,type,count(*) from event where run_id=? and t between ? and ? and guid in ({q}) and payload like '%1234846%' group by 1,2",(R,a,b)): fe[f,ty]+=n
print(P,'pulls ticks',dict(tot),sum(tot.values())/P,'k/pull',{k:round(v/P/1e3) for k,v in amt.items()}); print('tick size quartiles k',[round(x/1e3) for x in st.quantiles(am,n=4)]); print(fe)
