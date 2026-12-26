import sys
lab=sys.argv.pop(2); at=float(sys.argv.pop(2))
from common import *
for k,(l,run,inst,start,end) in KEYS.items():
    if l!=lab: continue
    T=start+at*1000
    for b,e,by,n,ent,hp in c.execute("select begin_ms,end_ms,end_by,u.name,u.entry,end_hp from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>=?)",(run,inst,T,T)): print(l,at,n,ent,f"{sec(k,b):.1f}-{sec(k,e or T):.1f}",by)
    for g in guids(k): print(SPEC[MEMBERS[g][2]],c.execute("select flags from member_sample where guid=? and run_id=? and t<=? order by t desc limit 6",(g,run,T)).fetchall())
