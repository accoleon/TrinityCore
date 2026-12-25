import sqlite3,json,sys,math
from collections import Counter
for db in sys.argv[1:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); print("==",db)
    Q=lambda s,*a:q.execute(s,a).fetchall()
    for kr,inst,s0,route in Q("select id,instance_id,started_ms,route from keystone_run order by route,id"):
        tank=[g for g, in Q("select guid from keystone_member where keystone_run=? and role='tank'",kr)] or [g for g,sp in Q("select guid,spec from keystone_member where keystone_run=?",kr) if sp in(250,104,268)]
        st=[(t,ty,json.loads(p)) for t,ty,p in Q("select t,type,payload from event_row where feature='pull' and type in('stand','stand_pack') and guid=? and t>?",tank[0],s0)]
        for x, in Q("select id from unit where entry=245567"):
            r=Q("select min(t),max(t) from creature_sample where instance_id=? and unit=? and t>?",inst,x,s0)[0]
            if not r[0]: continue
            a,b=r; e=Q("select x,y,hp,max_hp from creature_sample where instance_id=? and unit=? and t>=? order by t",inst,x,a); 
            ds=[]
            for dt in (0,3,6,9,12):
                p=Q("select x,y from member_sample where guid=? and t between ? and ? order by t limit 1",tank[0],a+dt*1000-400,a+dt*1000+600)
                ds.append("%.0f"%(math.hypot(p[0][0]-e[0][0],p[0][1]-e[0][1])/100) if p and a+dt*1000<=b+500 else ".")
            res=Counter(); gates=Counter(); refs=[]
            for t,ty,d in st:
                if a-500<=t<=b:
                    if ty=='stand':
                        res[d['result']+(f"({d.get('entry')})" if d['result'].startswith('stack') and d.get('entry')!=245567 else "")]+=1
                        if d['result'] in('stack_blocked',): refs.append({k:d[k] for k in('ground','hazard','healer','unengaged','floor') if d.get(k)})
                    else: gates[d.get('gate')]+=1
            rc=Counter()
            for z in refs:
                for k,v in z.items(): rc[k]+=v
            spir=Q("select 100*c.hp/c.max_hp from creature_sample c join unit u on u.id=c.unit where u.entry=245855 and c.instance_id=? and c.t between ? and ? and c.hp>0 group by u.id",inst,a-400,a+600)
            print(f"i{inst} {route[-8:]} {(a-s0)/1000:.0f}s +{(b-a)/1000:.0f} left{100*e[-1][2]//e[-1][3]}% spir{[z[0] for z in spir]} tank {'/'.join(ds)} ({e[0][0]/100:.0f},{e[0][1]/100:.0f}) stand{dict(res)} blk{dict(rc)} gates{dict(gates)}")
