"""leave_ours.py DB: the same for ours, by the place of the Raging Squall"""
import sqlite3,sys,math,json
from dl import fights
A=[]
for db in sys.argv[1].split(','):
    d=sqlite3.connect(f'file:../db/{db}.sqlite?mode=ro',uri=True)
    for eid,run,inst,a,e,res,ks in fights(d,3208):
        B=d.execute('select cs.t,cs.x/100.0,cs.y/100.0 from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and u.entry=244100 and cs.t between ? and ? order by cs.t',(run,inst,a,e)).fetchall()
        tk=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(ks[0],)).fetchone()[0]
        T=d.execute('select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tk,a,e)).fetchall()
        def at(L,s):
            r=[q for q in L if q[0]<=s]; return r[-1][1:] if r else None
        for c in range(0,6):
            s=a+13100+c*63100
            if s+15000>e: break
            p=at(B,s); t=at(T,s)
            if not p or not t: continue
            lv=next((i/4 for i in range(0,160) if (lambda q:q and math.hypot(q[0]-p[0],q[1]-p[1])>10)(at(B,s+i*250))),None)
            A.append((lv if lv is not None else 99,db,inst,ks[2],ks[1],c,'(%.0f,%.0f)'%p,['%.0f'%math.hypot(at(T,s+k*1000)[0]-t[0],at(T,s+k*1000)[1]-t[1]) for k in(2,3,4,6,8)]))
for x in A: print(*x)
v=sorted(x[0] for x in A); print('median',v[len(v)//2],'p90',v[int(.9*len(v))],'n',len(v),'later than 11 s',sum(q>11 for q in v))
