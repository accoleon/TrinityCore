import sqlite3,sys,math,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; H=int(sys.argv[2])
un={a:d for a,d in c.execute("select id,name from unit")}
for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
    mem={g:n[:4] for g,n in c.execute("select guid,name from keystone_member where keystone_run=?",(kid,))}
    for g in mem:
        for t,x,y,sp,src in c.execute("select t,x/100,y/100,spell,source from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?",(run,g,s,s+H*1000)):
            r=c.execute("select spell,source,kind,damage,absorbed,hp,max_hp,t from damage_taken where run_id=? and guid=? and t between ? and ? order by t desc limit 5",(run,g,t-4000,t)).fetchall()
            n=c.execute("select count(*) from creature_combat where instance_id=? and run_id=? and begin_ms<=? and (end_ms is null or end_ms>?)",(i,run,t,t)).fetchone()[0]
            print(K,round((t-s)/1000),mem[g],x,y,"fights",n,"|"," ; ".join(f"{un.get(a[1])} {a[0]} {a[2]} {100*a[3]/a[6]:.0f}%" for a in r))
