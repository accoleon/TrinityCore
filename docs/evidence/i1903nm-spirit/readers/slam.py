import sqlite3,json,math
d0={}
for f,i,who,at in(('w2.db',9,'Gouglorwa',334.9),('w3.db',30,'Braevkb',303.2),('w3.db',26,'Flarideisja',227.4),('w3.db',32,'Lelflelflogb',443.5),('w3.db',33,'Vouteiglelhb',606.6)):
    d=sqlite3.connect(f); r=d.execute("select max(run_id) from keystone_run").fetchone()[0]; st=d.execute("select started_ms from keystone_run where run_id=? and instance_id=?",(r,i)).fetchone()[0]
    g=d.execute("select guid from bot where name=?",(who,)).fetchone()[0]; T=st+at*1000
    print('##',f,i,who,at)
    bo=d.execute("select id from unit where entry=241812").fetchall()
    bs=d.execute("select t,x,y,o,spell from creature_sample where run_id=? and instance_id=? and unit in(%s) and t between ? and ? order by t"%','.join(str(b[0]) for b in bo),(r,i,T-7000,T+500)).fetchall()
    ms=d.execute("select t,x,y,hp,max_hp,spell,flags from member_sample where run_id=? and guid=? and t between ? and ? order by t",(r,g,T-7000,T+500)).fetchall()
    for m in ms:
        b=min(bs,key=lambda q:abs(q[0]-m[0])) if bs else None
        if b:
            a=math.atan2(m[2]-b[2],m[1]-b[1]); o=b[3]/ (1000 if abs(b[3])>7 else 1) if b[3] is not None else 0; da=(a-o+math.pi)%(2*math.pi)-math.pi
            print('  ',round((m[0]-T)/1000,1),'member',m[1]//100,m[2]//100,'hp',m[3]*100//m[4],'cast',m[5],'| boss',b[1]//100,b[2]//100,'o',b[3],'cast',b[4],'yd',round(math.hypot(m[1]-b[1],m[2]-b[2])/100,1),'angle',round(math.degrees(da)))
    for t,s,fe,ty,p in d.execute("select t,subsystem,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? order by t",(r,g,T-6500,T+300)):
        if fe in('shelter','controller','posture','hazard','avoid','dodge') or 'cone' in p or 'hazard' in p: print('     ',round((t-T)/1000,1),s,fe,ty,p[:330])
