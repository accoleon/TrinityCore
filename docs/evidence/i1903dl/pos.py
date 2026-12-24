import sqlite3,sys
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); inst=int(sys.argv[2]); a,b,step=map(float,sys.argv[3:6])
run,st=db.execute("select run_id,started_ms from keystone_run where instance_id=? order by run_id desc",(inst,)).fetchone()
names={}
s={}
for t,g,n,x,y,z,hp,mx in db.execute("select s.t,s.guid,b.name,s.x,s.y,s.z,s.hp,s.max_hp from member_sample s left join bot b on b.guid=s.guid where s.run_id=? and s.instance_id=? and s.t between ? and ? order by s.t",(run,inst,st+a*1000-3000,st+b*1000)):
    s.setdefault(n,[]).append(((t-st)/1000,x,y,z,hp/max(mx,1)))
print('t    ',*['%-20s'%n for n in s])
t=a
while t<=b:
    o=[]
    for n,l in s.items():
        c=[r for r in l if r[0]<=t]
        o.append('%5.0f,%5.0f,%3.0f %3d%%'%(c[-1][1],c[-1][2],c[-1][3],100*c[-1][4]) if c else '-')
    print('%5.0f'%t,*['%-20s'%q for q in o]); t+=step
