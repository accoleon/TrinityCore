import sqlite3,json,sys
db,k,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); types=set(sys.argv[5].split(",")) if len(sys.argv)>5 else set("engaged,add,means,step,result,cast,hazard,settle,phase,patrol_pass,patrol_wait,chain,route_pull,stand_reason,leftover,regroup,uncover,evade,corridor,walk_plan,kill,not_begun".split(","))
q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); r=q.execute("select max(run_id) from member_sample").fetchone()[0]
i,s=q.execute("select instance_id,started_ms from keystone_run where run_id=? and id=?",(r,k)).fetchone()
N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}; m={g:N[x] for g,x in q.execute("select guid,spec from keystone_member where keystone_run=?",(k,))}
last={}
for t,g,sub,ty,x,y,p in q.execute("select t,guid,subsystem,type,x,y,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t",(r,i,s+a*1000,s+b*1000)):
    if ty not in types or sub=="Combat": continue
    e=json.loads(p); key=(g if ty!="engaged" else t,ty,e.get("result"),e.get("reason"),e.get("why"),e.get("spawn_id"))
    if last.get(key,-1e9)>t-3000: continue
    last[key]=t
    print(f"{(t-s)/1000:.1f} {m.get(g,g)} {sub}.{ty} ({x:.0f},{y:.0f})",{c:(round(v,1) if isinstance(v,float) else v) for c,v in e.items() if c in("result","name","spawn_id","victim","why","reason","step","means","ms","ms_until_wind","spell","awake","chain","pack","x","y","walk","wait_s","in_pack","leg","hazard_ms","route_pull","patrols","entry","lead_ms","creatures")})
for bb,ee,n,l,eb,x,y in q.execute("select begin_ms,end_ms,u.name,u.low,end_by,begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and begin_ms<? and (end_ms is null or end_ms>?) order by begin_ms",(r,i,s+b*1000,s+a*1000)): print("combat",round((bb-s)/1000,1),ee and round((ee-s)/1000,1),n,l,eb,round(x),round(y))
