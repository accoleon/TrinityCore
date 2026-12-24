"""Where each group member stood and what it did as creatures of the given low guids joined.
usage: wake.py ARCHIVE LOW[,LOW] UNTIL_S [KEY]"""
import sqlite3,sys,json,math
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=q.execute("select max(run_id) from member_sample").fetchone()[0]
lows=set(int(x) for x in sys.argv[2].split(",")); until=int(sys.argv[3]); only=int(sys.argv[4]) if len(sys.argv)>4 else None
N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall():
    if only and kid!=only: continue
    m=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,)))
    for u,low,name,b,x,y in q.execute("select c.unit,u.low,u.name,begin_ms,begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and begin_ms<? order by begin_ms",(run,i,s+until*1000)).fetchall():
        if low not in lows or name.startswith(("Timid","Snake","Felg")): continue
        print(f"== key {kid} {low} {name} at {(b-s)/1000:.1f} s ({x:.0f},{y:.0f})")
        for sec in (-8,-6,-4,-3,-2,-1,0,1):
            o=[]
            for g,sp in sorted(m.items(),key=lambda k:list(N).index(k[1])):
                r=q.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,b+sec*1000)).fetchone()
                if r: o.append(f"{N[sp]} {r[0]/100:.0f},{r[1]/100:.0f} ({math.hypot(r[0]/100-x,r[1]/100-y):.0f})")
            print("  ",sec," | ".join(o))
        gl=",".join(map(str,m))
        for t,g,sp,a,k in q.execute("select t,guid,spell,amount,kind from damage_done where run_id=? and instance_id=? and target=? and t between ? and ? order by t limit 5",(run,i,u,b-1500,b+3000)): print("   dmg",(t-b)/1000,N.get(m.get(g),g),sp,a,k)
        for t,g,ty,p in q.execute(f"select t,guid,type,payload from event_row where run_id=? and guid in ({gl}) and t between ? and ? and type in ('cast_verified','action','cast','member_way','add','engaged','spell','rotation') order by t",(run,b-3000,b+400)):
            print("   ev",(t-b)/1000,N.get(m.get(g),g),ty,p[:200])
