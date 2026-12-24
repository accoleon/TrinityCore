import sqlite3,sys,math
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=q.execute("select max(run_id) from member_sample").fetchone()[0]
a,b=int(sys.argv[2]),int(sys.argv[3]); N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}
planned=set(int(x) for x in sys.argv[4].split(",")) if len(sys.argv)>4 else set()
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall():
    m=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))); o=[]
    for t,x,y,low,n in q.execute("select begin_ms,begin_x,begin_y,u.low,u.name from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and begin_ms between ? and ? order by begin_ms",(run,i,s+a*1000,s+b*1000)).fetchall():
        if n.startswith(("Timid","Snake")): continue
        near=min((math.hypot(r[0]/100-x,r[1]/100-y),N[sp]) for g,sp in m.items() for r in [q.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,t)).fetchone()] if r)
        o.append(f"{round((t-s)/1000)}:{low}{n[:4]}({x:.0f},{y:.0f}){near[1]}{near[0]:.0f}")
    print(kid,len(o)," ".join(o))
