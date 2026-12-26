import sqlite3,sys,math,json
from dl import fights
db,inst,lo,hi=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
d=sqlite3.connect(f'file:../db/{db}.sqlite?mode=ro',uri=True)
F=[f for f in fights(d,3208) if f[2]==inst][-1 if len(sys.argv)<6 else int(sys.argv[5])]; eid,run,inst,a,e,res,ks=F
tank=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(ks[0],)).fetchone()[0]
ev=[(t,ty,json.loads(p)) for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and (feature in('encounter','steer','avoid','owner','way') or type='order' and payload like '%\"tank\"%')",(run,tank,a+lo*1000,a+hi*1000))]
for t,x,y,f,s in d.execute('select t,x/100.0,y/100.0,flags,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tank,a+lo*1000,a+hi*1000)):
    sq=sorted((round(math.hypot(q[0]/100-x,q[1]/100-y),1),round(q[0]/100),round(q[1]/100)) for q in d.execute('select cs.x,cs.y,max(cs.t) from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and u.entry=244696 and cs.t between ? and ? group by cs.unit',(run,inst,t-1500,t+500)))
    b=d.execute('select cs.x/100.0,cs.y/100.0 from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and u.entry=244100 and cs.t<=? order by cs.t desc limit 1',(run,inst,t)).fetchone()
    E=[(ty,{k:(round(v,1) if isinstance(v,float) else v) for k,v in p.items() if k in('state','spot_x','spot_y','why','way','reason','dest_x','dest_y','owner','by','what','way_x','way_y','spell')}) for tt,ty,p in ev if t-500<tt<=t and not(ty=='order' and p.get('role')=='hold')]
    print('%.1f (%.1f,%.1f) c%.1f sp%s boss (%.0f,%.0f) sq %s'%((t-a)/1000,x,y,math.hypot(x-4587.5,y+5209.5),s,*b,sq[:4]),str(E)[:420])
