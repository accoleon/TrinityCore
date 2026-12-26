"""pulvtank.py ARCHIVE: each Pulverize cast (enemy_cast_begin 1240280): the tank's yards from the caster at the begin, the end; whether a Glacial Tomb held the tank; what it cast meanwhile."""
from common import *
import math
u={i:(g,n,e) for i,g,n,e in c.execute("select id,guid,name,entry from unit")}
S=[]
for k,(l,run,inst,s,e) in KEYS.items():
    g=guids(k,250)[0]; seen=[]
    B=sorted({t for t,p in c.execute("select t,payload from event_row where run_id=? and type='enemy_cast_begin' and t between ? and ? and payload like '%1240280%'",(run,s,e)) if json.loads(p).get("instance_id")==inst and json.loads(p).get("spell")==1240280})
    for t in B:
        if seen and t-seen[-1]<3000: continue
        seen.append(t)
        av=[i for i,v in u.items() if v[2]==241869]
        q=lambda a: c.execute(f"select x/100.0,y/100.0 from creature_sample where instance_id=? and run_id=? and unit in ({','.join(map(str,av))}) and t between ? and ? order by abs(t-?) limit 1",(inst,run,a-1500,a+1500,a)).fetchone()
        m=lambda a: c.execute("select x/100.0,y/100.0 from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1",(g,a-900,a+900,a)).fetchone()
        d=[round(math.dist(q(a),m(a)),1) if q(a) and m(a) else None for a in (t,t+1000,t+2000,t+3000,t+3900)]
        hit=c.execute("select t from damage_taken where guid=? and spell=1240280 and kind='spell' and t between ? and ?",(g,t,t+5500)).fetchone()
        tomb=[(round((a-t)/1000,1),w) for a,w in c.execute("select t,'h' from damage_taken where guid=? and spell=1241464 and t between ? and ?",(g,t-3000,t+5000))]
        cs=[(round((a-t)/1000,1),p.get('spell')) for a,_,p in rows(k,"rotation","cast_verified",t-500,t+4200,g)]
        S.append((l,bool(hit),bool(tomb))); 
        if hit or tomb: print(l,f"{sec(k,t):.1f} yd at 0,1,2,3,3.9 s {d} HIT {bool(hit)} tomb ticks {tomb} casts {cs}")
print('casts',len(S),'hit',sum(x[1] for x in S),'tomb on the tank meanwhile',sum(x[2] for x in S))
