import sqlite3,json,math,sys
d=sqlite3.connect('file:../bots-events.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
k=int(sys.argv[1]);a,b=float(sys.argv[2]),float(sys.argv[3]); sp=int(sys.argv[4]) if len(sys.argv)>4 else 62
rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=? order by run_id desc',(k,)).fetchone()
g=d.execute('select guid from keystone_member where keystone_run=? and spec=?',(k,sp)).fetchone()[0]
R=[]
for t,x,y,h,m in d.execute('select t,x,y,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?',(rn,g,st+a*1000,st+b*1000)): R.append((t,f"POS {x/100:.0f},{y/100:.0f} tender {math.hypot(x/100-4307,y/100+5178):.0f} hp {100*h/m:.0f}"))
for t,f,ty,p in d.execute('select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ?',(rn,g,st+a*1000,st+b*1000)):
    if ty=='assist' : p=p[:60]
    if f in('metrics','damage','heal','pull') : continue
    R.append((t,f'{f}.{ty} {p[:210]}'))
last='';n=0
for t,x in sorted(R):
    if x==last: continue
    last=x; print(round((t-st)/1000,2),x)
