# per Avatar of Determination fight: Harsh Winds' start and end relative to the tag, each member's shelter (index, seconds held) and its distance to the tank at the tombs
import sys
from common import *
for P in parties():
    pos=collections.defaultdict(list)
    for t,g,x,y in P.c.execute(f"select t,guid,x,y from event where run_id=? and guid in({P.q}) and t between ? and ? and x is not null order by t",(P.run,P.o,P.e)): pos[g].append((t,x,y))
    def at(g,t):
        a=pos[g]; i=bisect.bisect(a,(t,1e9,0))-1; return a[i][1:] if i>=0 else None
    sh=P.ev("feature='shelter' and json_extract(payload,'$.ms_until_wind') is not null")
    tk=P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1241464"); seen=set()
    pv=[r[0] for r in P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1240280") if r[1]==P.tank]
    for r in [r for r in P.ev("feature='pull' and type='engaged'") if r[5]['entry']==241869]:
        if r[5]['guid'] in seen: continue
        seen.add(r[5]['guid']); tg=r[0]; f=[k[0]-2000 for k in tk if tg<k[0]<tg+30000]; tomb=f[0] if f else tg+9000
        W=set()
        for t,g,x,y,ty,p in sh:
            if tg-30000<t<tg+30000:
                w=t+p['ms_until_wind'] if p['phase']!='wind' else None
                if w and 'ms_until_calm' in p: W.add((round((w-tg)/1000),round((t+p['ms_until_calm']-tg)/1000)))
        out={}
        for g in P.m:
            s=[(round((t-tg)/1000,1),p['index']) for t,gg,x,y,ty,p in sh if gg==g and ty=='target' and p['result']=='picked' and tg-15000<t<tomb+2000]
            c=at(P.tank,tomb); m=at(g,tomb); out[P.names[g][:4]]=(round(((m[0]-c[0])**2+(m[1]-c[1])**2)**.5),s[-3:])
        c=at(P.tank,tomb)
        print(P.suf,r[5]['spawn_id'],f"tombs +{(tomb-tg)/1000:.1f} tank at ({c[0]:.0f},{c[1]:.0f}) hit {any(0<p-tomb<11000 for p in pv)}",'winds',sorted(W)[:6]); print('     ',out)
