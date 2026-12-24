import sqlite3,sys,json
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); until=int(sys.argv[2])
run=q.execute("select max(run_id) from member_sample").fetchone()[0]
N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall():
    m=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,)))
    g=[];w=[];er=0;tb=0
    for t,ty,p in q.execute("select t,type,payload from event_row where run_id=? and instance_id=? and t<? and type in('chain','errand','turned_back','patrol_pass') order by t",(run,i,s+until*1000)):
        e=json.loads(p); r=e.get("result"); at=round((t-s)/1000)
        if ty=="chain" and r in("begin","nothing_to_gather"): g.append((at,e["chain"] if e["chain"]<9999 else "carry"))
        if ty=="chain" and r=="gathered": g.append((at,"gathered",e.get("pack")))
        if ty=="errand": er+=1
        if ty=="turned_back": tb+=1
        if ty=="patrol_pass" and e.get("walk") in("draw","back"): w.append((at,e["walk"],e["result"],e.get("wait_s",-1)))
    d=[]
    for guid,sp in m.items():
        prev=1
        for t,hp in q.execute("select t,hp from member_sample where run_id=? and guid=? and instance_id=? and t between ? and ? order by t",(run,guid,i,s,s+until*1000)):
            if hp==0 and prev>0: d.append((round((t-s)/1000),N[sp]))
            prev=hp
    j=[(u,round((b-s)/1000)) for u,b in q.execute("select u.low,begin_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=245855 and begin_ms<?",(run,i,s+until*1000))]
    mx=q.execute("select max(t) from member_sample where run_id=? and instance_id=?",(run,i)).fetchone()[0]
    print(f"key {kid} to {round((mx-s)/1000)} s | deaths {sorted(d)} | spirits {j} | errands {er} back {tb}\n    {g}\n    {w}")
