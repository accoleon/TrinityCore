import sqlite3,collections,math,json,sys
c=sqlite3.connect('ny.sqlite')
tot=collections.Counter(); rows=[]
for k,i,s,rt in c.execute("select id,instance_id,started_ms,route from keystone_run where run_id=2").fetchall():
    m=c.execute("select guid,name from keystone_member where keystone_run=? and spec=62",(k,)).fetchone()
    if not m: continue
    tank,=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
    H=c.execute("select d.t,d.target,u.entry,u.name from damage_done d join unit u on u.id=d.target where d.run_id=2 and d.guid=? and d.spell=7268 and d.t between ? and ? order by d.t",(m[0],s,s+130000)).fetchall()
    g=[]
    for h in H:
        if g and h[0]-g[-1][0][0]<60 and h[1] not in {x[1] for x in g[-1]}: g[-1].append(h)
        else: g.append([h])
    one=[w for w in g if len(w)==1]
    cnt=collections.Counter()
    for w in one:
        t,u=w[0][0],w[0][1]
        S=c.execute("select unit,x/100.0,y/100.0,hp from creature_sample where instance_id=? and run_id=2 and t between ? and ?",(i,t-700,t+300)).fetchall()
        P={q[0]:q[1:3] for q in S if q[3]>0}
        near=sum(1 for q,p in P.items() if q!=u and u in P and math.hypot(p[0]-P[u][0],p[1]-P[u][1])<=10)
        near5=sum(1 for q,p in P.items() if q!=u and u in P and math.hypot(p[0]-P[u][0],p[1]-P[u][1])<=8)
        tk=c.execute("select x/100.0,y/100.0 from member_sample where run_id=2 and guid=? and t between ? and ?",(tank,t-700,t+300)).fetchone()
        ty=math.hypot(tk[0]-P[u][0],tk[1]-P[u][1]) if tk and u in P else -1
        o=c.execute("select payload from event_row where run_id=2 and guid=? and t between ? and ? and type='assist' and payload like '%\"attack\"%' order by t desc limit 1",(m[0],t-15000,t)).fetchone()
        why=json.loads(o[0])['reason'][:60] if o else ''
        cnt[(w[0][3],'near10=%d'%min(near,9),'tank %d0s yd'%(ty//10), why)]+=1
    print(rt,m[1],'waves',len(g),'single',len(one))
    for a,b in cnt.most_common(6): print('    ',b,a)
