import sqlite3,json,sys,math
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
for i,k,s in q.execute("select instance_id,id,started_ms from keystone_run").fetchall():
    N=dict(q.execute("select guid,name from keystone_member where keystone_run=?",(k,)))
    d0=q.execute("select min(t) from event_row where instance_id=? and type='chain' and json_extract(payload,'$.chain')=2147725460",(i,)).fetchone()[0]
    for u,b,x,y in q.execute("select c.unit,c.begin_ms,c.begin_x,c.begin_y from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry in(245855,241816) and c.begin_ms>? and c.begin_ms<?",(i,d0 or s+200000,s+345000)):
        near=[]
        for g,n in N.items():
            m=q.execute("select x,y from member_sample where instance_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(i,g,b-1500,b+1500,b)).fetchone()
            if m: near.append((round(math.hypot(m[0]/100-x,m[1]/100-y)),n[:-2],m[0]//100,m[1]//100))
        td=[(round(math.hypot(a/100-x,c/100-y)),e) for a,c,e in q.execute("select x,y,u.entry from creature_sample c join unit u on u.id=c.unit where c.instance_id=? and c.t between ? and ? and u.entry=241814 group by c.unit",(i,b-1000,b+1000))]
        h=[(round((t-b)/1000,1),N.get(g),sp) for t,g,sp in q.execute("select t,guid,spell from damage_done where instance_id=? and target=? order by t limit 2",(i,u))]
        print(i,"begin",round((b-s)/1000,1),(round(x),round(y)),"members",sorted(near)[:3],"Tender yd",td,"first hits",h)
