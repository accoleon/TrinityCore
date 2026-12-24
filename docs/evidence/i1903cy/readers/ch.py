import sqlite3,sys,json
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=q.execute("select max(run_id) from member_sample").fetchone()[0]
kid,a,b=int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); ty=sys.argv[5].split(","); N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}
i,s=q.execute("select instance_id,started_ms from keystone_run where id=? and run_id=?",(kid,run)).fetchone()
m={g:N[p] for g,p in q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}
last={}
for t,g,y,p in q.execute(f"select t,guid,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type in ({','.join('?'*len(ty))}) order by t",(run,i,s+a*1000,s+b*1000,*ty)):
    e=json.loads(p); k=(y,g,e.get("result"),e.get("what"),e.get("why"),e.get("at"))
    if last.get(k,-9e9)>t-2500: continue
    last[k]=t; print(f"{(t-s)/1000:.1f} {y} {m.get(g,g)}",str({x:(round(v,1) if isinstance(v,float) else v) for x,v in e.items() if x not in("group","instance_id","map","entry","chance","seconds","leg","hold") and v not in(-1,"",0)})[:330])
