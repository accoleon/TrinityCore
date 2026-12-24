import sqlite3,sys,math
q=sqlite3.connect(f"file:{sys.argv[5]}?mode=ro",uri=True); run=q.execute("select max(run_id) from member_sample").fetchone()[0]
kid,a,b,st=map(int,sys.argv[1:5]); N={250:"T",65:"H",71:"A",262:"E",261:"S"}
i,s=q.execute("select instance_id,started_ms from keystone_run where run_id=? and id=?",(run,kid)).fetchone(); m=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,)))
R=[u for u,in q.execute("select distinct c.unit from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241876 and c.x between 445000 and 448200 and c.y between -549000 and -541000",(run,i))]
for t in range(a,b,st):
    o=[]
    for g,sp in m.items():
        r=q.execute("select x,y,hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,s+t*1000)).fetchone(); o.append(f"{N[sp]} {r[0]/100:.0f},{r[1]/100:.0f}")
    c=q.execute(f"select x,y,t from creature_sample where run_id=? and unit in({','.join(map(str,R)) or 0}) and t<=? order by t desc limit 1",(run,s+t*1000)).fetchone()
    print(kid,t," | ".join(o),"| pair",c and (round(c[0]/100),round(c[1]/100),"age",round(s/1000+t-c[2]/1000)))
