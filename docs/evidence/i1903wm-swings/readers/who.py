"""who.py ARCHIVE KEY SECOND: for each creature that swung at the member who died at SECOND in its last 1 s: who had hit it with what since 12 s before (first five hits and sums per member and spell), the tank's yards."""
from common import *
import math,collections
u={i:(n,g[-4:]) for i,n,g in c.execute("select id,name,guid from unit")}
k=next(i for i,v in KEYS.items() if v[0]==sys.argv[2]); _,run,inst,s,e=KEYS[k]; T=s+float(sys.argv[3])*1000
d=min(rows(k,'death','died'),key=lambda x:abs(x[0]-T)); t,g=d[0],d[1]
G=guids(k); ns={m:SPEC[MEMBERS[m][2]] for m in G}
for so, in c.execute("select distinct source from damage_taken where guid=? and run_id=? and kind='melee' and t between ? and ?",(g,run,t-1000,t+100)).fetchall():
    print(u[so])
    A=collections.OrderedDict()
    for x,m,sp,a,ab in c.execute(f"select t,guid,spell,amount,absorbed from damage_done where run_id=? and target=? and guid in ({','.join(map(str,G))}) and t between ? and ? order by t",(run,so,t-20000,t+100)):
        v=A.setdefault((ns[m],sp),[x,0,0]); v[1]+=1; v[2]+=a or 0; v.append(x)
    for (m,sp),v in A.items(): print(f"   {m} {spell(sp)} first {sec(k,v[0]):.2f} last {sec(k,v[-1]):.2f} x{v[1]} {v[2]//1000}k")
for a,m,p in rows(k,'target','threat_hold',t-4000,t+100)+rows(k,'target','left_to_tank',t-12000,t+100): print(f"{sec(k,a):.2f}",ns[m],{q:p.get(q) for q in('what','target','mine','hers','share_pct','blow_share','tank_threat_pct','target_guid')})
