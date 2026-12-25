import sqlite3,json,sys
s,inst,name,a,b=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5]); d=sqlite3.connect(s+'.db')
st=d.execute("select started_ms from keystone_run where run_id=(select max(run_id) from keystone_run) and instance_id=?",(inst,)).fetchone()[0]
g=d.execute("select guid from bot where name like ?",(name+'%',)).fetchall()
g=[x[0] for x in g if d.execute("select 1 from member_sample where guid=? and instance_id=? limit 1",(x[0],inst)).fetchone()][0]
R=[(t,'S',f"{x/100:.0f},{y/100:.0f} f{f} sp{sp}") for t,x,y,f,sp in d.execute("select t,x,y,flags,spell from member_sample where guid=? and t between ? and ?",(g,st+a*1000,st+b*1000))]
R+=[(t,'E',f"{ss}.{f}.{ty} "+' '.join(f"{k}={v}" for k,v in json.loads(p).items() if k not in('group','instance_id','party') and v not in('',0,-1,False,None))[:260]) for t,ss,f,ty,p in d.execute("select t,subsystem,feature,type,payload from event_row where guid=? and t between ? and ?",(g,st+a*1000,st+b*1000)) if not (f=='controller' and ty=='order' and f'"bot":"{name}' not in p) and not (ss=='Combat' and f in('rotation','spec'))]
for t,k,x in sorted(R): print(f"{(t-st)/1000:.1f} {k} {x}")
