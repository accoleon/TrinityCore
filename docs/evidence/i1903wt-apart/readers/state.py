import sqlite3,sys,json
c=sqlite3.connect('file:live/live.sqlite?mode=ro',uri=True)
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall():
    M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
    if not M: continue
    tk=next(g for g in M if M[g][2]=='tank')
    P=[(g,c.execute('select t,x,y,hp from member_sample where run_id=? and guid=? order by t desc limit 1',(R,g)).fetchone()) for g in M]
    f=c.execute('select min(begin_ms) from creature_combat where run_id=? and instance_id=?',(R,ins)).fetchone()[0]
    ent=[((t-s)/1000,ty,json.loads(p)) for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='shelter' and type in('entry') order by t desc limit 2",(R,tk))]
    now=max(p[0] for g,p in P if p)
    d=c.execute("select count(*) from event_row where run_id=? and instance_id=? and feature='death' and type='died'",(R,ins)).fetchone()[0]
    print(M[tk][0][-2:],round((now-s)/1000),'first fight',f and round((f-s)/1000),'deaths',d,'pos',[(M[g][1],round(p[1]/100),round(p[2]/100)) for g,p in P if p][:5],[(round(a),b.get('result'),b.get('why')) for a,ty,b in ent])
