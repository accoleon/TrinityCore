"""pos.py ARCHIVE label lo hi step: every member's place, hp%, target, and the drawn pack's hp"""
import sys
lab=sys.argv.pop(2); lo=float(sys.argv.pop(2)); hi=float(sys.argv.pop(2)); step=float(sys.argv.pop(2))
from common import *
for k,(l,run,inst,start,end) in KEYS.items():
    if l!=lab: continue
    gs=guids(k); t=lo
    while t<=hi:
        out=[]
        for g in gs:
            r=c.execute("select t,x,y,hp,max_hp,spell from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1",(g,run,start+t*1000)).fetchone()
            if r: out.append(f"{SPEC[MEMBERS[g][2]][:4]}({r[1]},{r[2]}){100*r[3]//max(1,r[4])}%")
        cr=c.execute("select count(*),sum(hp),sum(max_hp) from (select unit,hp,max_hp,flags,max(t) from creature_sample where run_id=? and instance_id=? and t between ? and ? group by unit) where hp>0",(run,inst,start+t*1000-1500,start+t*1000)).fetchone()
        print(f"{t:.0f}",' '.join(out),'creat',cr[0],f"{(cr[1] or 0)/1e6:.0f}/{(cr[2] or 0)/1e6:.0f}M")
        t+=step
