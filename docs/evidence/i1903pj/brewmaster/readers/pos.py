import sqlite3,sys,math
db,inst,a,b,step=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
d=sqlite3.connect(db+'.sqlite')
ki,st,ru=d.execute("select id,started_ms,run_id from keystone_run where instance_id=? and route='log-24460440'",(inst,)).fetchone()
g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
nm=dict(d.execute('select id,name from unit'))
t=a
while t<b:
    T=st+t*1000
    q=d.execute('select x,y,o,hp,max_hp,target,flags,spell from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1',(g,ru,T)).fetchone()
    x,y,o=q[0]/100,q[1]/100,q[2]/1000 if abs(q[2])>10 else q[2]
    L=[]
    for u in d.execute('select unit,x,y,target,hp,max_hp,max(t) from creature_sample where instance_id=? and run_id=? and t between ? and ? group by unit',(inst,ru,T-900,T)):
        dx,dy=u[1]/100-x,u[2]/100-y; r=math.hypot(dx,dy)
        if r<14: an=(math.degrees(math.atan2(dy,dx)-o)+180)%360-180; L.append((r,round(an),nm[u[0]][:9],nm.get(u[3],'-')[:8] if u[3] else '-'))
    L.sort(); tgt=nm.get(q[5],'-')
    print(f"{t:5.1f} hp{100*q[3]/q[4]:3.0f} ({x:.1f},{y:.1f}) o{math.degrees(o):4.0f} tgt {tgt[:14]:14} fl{q[6]} beh {sum(abs(l[1])>90 and l[0]<8 for l in L)}/{sum(l[0]<8 for l in L)}",' '.join(f"{n[:5]}{r:.0f}@{an}" for r,an,n,v in L)[:230])
    t+=step
