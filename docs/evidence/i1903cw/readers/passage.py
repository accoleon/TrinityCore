"""Per key: the snow field's passage rows, the fights of the two Glacial Revenants and the three Frostfangs beside them, the pulls gathered, forces and deaths."""
import sqlite3,sys,json,math
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=q.execute("select max(run_id) from member_sample").fetchone()[0]
N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}
for kid,i,s,f,need in q.execute("select id,instance_id,started_ms,forces,forces_need from keystone_run where run_id=? order by id",(run,)).fetchall():
    m=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,)))
    last=q.execute("select max(t) from member_sample where run_id=? and instance_id=?",(run,i)).fetchone()[0]
    print(f"key {kid} to {round((last-s)/1000)} s forces {f}/{need}")
    d=[]
    for g,sp in m.items():
        p=1
        for t,hp in q.execute("select t,hp from member_sample where run_id=? and guid=? and instance_id=? and t>=? order by t",(run,g,i,s)):
            if hp==0 and p>0: d.append((round((t-s)/1000),N[sp]))
            p=hp
    print("  deaths",sorted(d))
    for t,ty,g,p in q.execute("select t,type,guid,payload from event_row where run_id=? and instance_id=? and t>=? and (type in('means','step','cast','result','uncover','settle') and payload like '%\"passage\"%' or type='chain' and (payload like '%\"gathered\"%' or payload like '%\"begin\"%')) order by t",(run,i,s)):
        e=json.loads(p); print("  ",round((t-s)/1000),ty,{k:e[k] for k in("result","chain","pack","passage","means","offers","step","ms","awake","pull","spell") if k in e})
    for b,n,x,y,low,e,why in q.execute("select begin_ms,u.name,begin_x,begin_y,u.low,end_ms,end_by from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and begin_x between 4440 and 4482 and begin_y between -5495 and -5410 and u.entry in(241874,241876)",(run,i)):
        print("   JOIN",round((b-s)/1000),n,round(x),round(y),"ended",e and round((e-s)/1000),why)
