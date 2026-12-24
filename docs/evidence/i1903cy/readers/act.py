import sqlite3,sys,json
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=q.execute("select max(run_id) from member_sample").fetchone()[0]
kid,a,b=int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
i,s=q.execute("select instance_id,started_ms from keystone_run where id=? and run_id=?",(kid,run)).fetchone()
N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}; m={g:N[p] for g,p in q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}
nm=lambda u:(q.execute("select low,name from unit where id=?",(u,)).fetchone() or (u,""))
hc=[r[1] for r in q.execute("pragma table_info(heal_done)")]
A=[]
for t,g,sp,u,am in q.execute("select t,guid,spell,target,amount from damage_done where run_id=? and instance_id=? and t between ? and ?",(run,i,s+a*1000,s+b*1000)): A.append((t,"dmg",m.get(g),sp,nm(u)[0],am))
for t,g,sp in q.execute("select t,guid,spell from heal_done where run_id=? and t between ? and ? and guid in (%s)"%",".join(map(str,m)),(run,s+a*1000,s+b*1000)): A.append((t,"heal",m.get(g),sp,"",""))
seen={}
for t,k,g,sp,u,am in sorted(A,key=lambda r:r[0]): seen.setdefault((round((t-s)/1000,1),k,g,sp),[]).append(u)
for k,v in seen.items(): print(k,v if any(v) else len(v))
