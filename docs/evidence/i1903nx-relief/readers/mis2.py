import sqlite3,collections,math,json
c=sqlite3.connect('nr.sqlite')
for k,i,s,rt in c.execute("select id,instance_id,started_ms,route from keystone_run where run_id=7").fetchall():
    m=c.execute("select guid,name from keystone_member where keystone_run=? and spec=62",(k,)).fetchone()
    if not m: continue
    tank,=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
    H=c.execute("select d.t,d.target,u.name from damage_done d join unit u on u.id=d.target where d.run_id=7 and d.guid=? and d.spell=7268 and d.t between ? and ? order by d.t",(m[0],s,s+130000)).fetchall()
    g=[]
    for h in H:
        if g and h[0]-g[-1][0][0]<60 and h[1] not in {x[1] for x in g[-1]}: g[-1].append(h)
        else: g.append([h])
    seen=set()
    for w in g:
        if len(w)>1: continue
        t,u=w[0][0],w[0][1]
        if (u,t//4000) in seen: continue
        seen.add((u,t//4000))
        S=c.execute("select unit,x/100.0,y/100.0,hp,max_hp from creature_sample where instance_id=? and run_id=7 and t between ? and ?",(i,t-700,t+300)).fetchall()
        P={q[0]:q[1:] for q in S if q[3]>0}
        q=lambda G:c.execute("select x/100.0,y/100.0 from member_sample where run_id=7 and guid=? and t between ? and ?",(G,t-700,t+300)).fetchone()
        me,tk=q(m[0]),q(tank)
        if not me or not tk: continue
        d=sorted(round(math.hypot(p[0]-me[0],p[1]-me[1])) for p in P.values())
        hp=P.get(u); 
        ph=c.execute("select payload from event_row where run_id=7 and guid=? and type='stand_pack' and t<=? order by t desc limit 1",(tank,t)).fetchone()
        print(rt,m[1],'%.1f'%((t-s)/1000),w[0][2],'hp %.1fM'%(hp[2]/1e6) if hp else '','mage to tank %.0f, target to tank %s, creatures within 40 yd of mage %d of %d, their yd %s'%(math.hypot(me[0]-tk[0],me[1]-tk[1]),'%.0f'%math.hypot(hp[0]-tk[0],hp[1]-tk[1]) if hp else '?',sum(x<=43 for x in d),len(d),d[:12]))
