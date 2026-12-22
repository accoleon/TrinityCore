import sys; sys.path.insert(0,'.')
from db import *
for (eid,inst,o,e,res) in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=50 and name like '%Sentinel%'").fetchall():
    s=[x for x in K if K[x][1]==inst][0]; q=",".join(map(str,mem(s)))
    print(f"== enc{eid} {s} {(e-o)/1000:.0f}s")
    for t,g,p,x,y in c.execute(f"select t,guid,payload,x,y from event where run_id=50 and guid in ({q}) and t between ? and ? and feature='damage' and type='taken' and json_extract(payload,'$.spell') in (1235641,1235635,1297749,1263597,1236289,1235795) order by t",(o,e)).fetchall():
        d=json.loads(p)
        prev=c.execute("select t,feature,type,payload from event where run_id=50 and guid=? and t between ? and ? and (feature in('avoid','encounter','knockback','spacing') or (feature='owner' and type in('claim','refused')) or (feature='steer' and type='leg')) order by t desc limit 6",(g,t-2500,t)).fetchall()
        print(f" {(t-o)/1000:6.1f} {names[g][:4]} sp{d['spell']} orig {d['original']/1e3:.0f}k rem {d['health_removed']/1e3:.0f}k hp {d['hp']/d['max_hp']*100:.0f}% ({x:.1f},{y:.1f})")
        for u,f,ty,pp in prev[:5]:
            z=json.loads(pp); 
            for k in('group','instance_id','map'): z.pop(k,None)
            print(f"        {(u-t)/1000:.1f} {f}.{ty} {json.dumps(z)[:230]}")
