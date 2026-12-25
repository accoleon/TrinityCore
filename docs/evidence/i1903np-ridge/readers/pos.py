# member positions every STEP s in a window. usage: pos.py DB RUN INST A B STEP
import sqlite3,sys
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run,inst=int(sys.argv[2]),int(sys.argv[3]); a,b,s=map(float,sys.argv[4:7])
st=d.execute("select started_ms from keystone_run where run_id=? and instance_id=?",(run,inst)).fetchone()[0]
M=d.execute("select m.guid,m.name,m.role,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,inst)).fetchall()
print('      ',[(m[1],m[2],m[3]) for m in M]); t=a
while t<=b:
    o=[]
    for g,*_ in M:
        r=d.execute("select x,y,hp,max_hp,flags from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,st+t*1000)).fetchone()
        o.append('-' if not r else f"{r[0]/100:.0f},{r[1]/100:.0f} {100*r[2]//max(1,r[3])}%")
    print(f"{t:.0f}",' | '.join(o)); t+=s
