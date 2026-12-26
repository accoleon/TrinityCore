"""near.py ARCHIVE KEY SECOND SPEC BEFORE: where the creatures in the fight stand to the member, the tank and whom they face, once a second."""
from common import *
import math
k=next(i for i,v in KEYS.items() if v[0]==sys.argv[2]); at=float(sys.argv[3]); sp=int(sys.argv[4]); b=float(sys.argv[5]); _,run,inst,s,e=KEYS[k]
u={i:(n,x) for i,n,x in c.execute("select id,name,entry from unit")}; me=guids(k,sp)[0]; tk=guids(k,250)[0]
def P(g,t): return c.execute("select x/100.0,y/100.0,hp*100.0/max_hp from member_sample where guid=? and t<=? order by t desc limit 1",(g,t)).fetchone()
hits=c.execute(f"select t,source,guid,spell,outcome from damage_taken where run_id=? and t between ? and ? and guid in ({','.join(map(str,guids(k)))})",(run,s+int((at-b)*1000),s+int((at+1)*1000))).fetchall()
for t,un,x,y,f,tg in c.execute("select t,unit,x/100.0,y/100.0,flags,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t,unit",(run,inst,s+int((at-b)*1000),s+int((at+.9)*1000))):
    m,q=P(me,t),P(tk,t); print(f"{sec(k,t):.2f} {u[un][0]} {un} fl {f} to member {math.dist((x,y),m[:2]):.1f} to tank {math.dist((x,y),q[:2]):.1f} target {tg} {MEMBERS.get(tg,(0,'?',0))[1]}")
print('target ids', {g:MEMBERS[g][1] for g in guids(k)})
for g in (me,tk):
    for t,x,y,h,m in c.execute("select t,x/100.0,y/100.0,hp,max_hp from member_sample where guid=? and t between ? and ? order by t",(g,s+int((at-b)*1000),s+int((at+1)*1000))): print(MEMBERS[g][1],f"{sec(k,t):.2f} ({x:.1f},{y:.1f}) {100*h/m:.0f}%")
