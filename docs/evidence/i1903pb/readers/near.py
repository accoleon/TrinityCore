"""member places round a second: near.py DB RUN INST T0 T1 [step]"""
import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run,i=int(sys.argv[2]),int(sys.argv[3]); a,b=float(sys.argv[4]),float(sys.argv[5]); st=float(sys.argv[6]) if len(sys.argv)>6 else 1
k,s=c.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,i)).fetchone()
M=dict(c.execute('select guid,spec from keystone_member where keystone_run=?',(k,)))
t=a
while t<=b:
    P={sp:c.execute('select x/100.0,y/100.0,100*hp/max_hp,spell from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,g,s+t*1000)).fetchone() for g,sp in M.items()}
    C=c.execute("select n,x,y,e from (select u.name n,cs.x/100.0 x,cs.y/100.0 y,u.entry e,row_number() over(partition by unit order by t desc) r from creature_sample cs join unit u on u.id=cs.unit where run_id=? and instance_id=? and t between ? and ?) where r=1",(run,i,s+t*1000-2500,s+t*1000)).fetchall()
    print(t,' '.join(f"{sp}:({p[0]:.0f},{p[1]:.0f}){p[2]}%" for sp,p in P.items() if p),'|',' '.join(f"{n[:9]}({x:.0f},{y:.0f})" for n,x,y,e in C if n[:3] in('The','Ava','Ter','Gla','San')))
    t+=st
