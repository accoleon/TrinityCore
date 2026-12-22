"""errand_cost.py DB RUN: per +24 party the bush's use, the first damage of the tank, the user and the other dealers after the key's start, the stand, and seconds of the user's damage in the 30 s after the stand"""
import sqlite3,sys,json
from names import names
db,run=sys.argv[1],int(sys.argv[2]);c=sqlite3.connect(f"file:{db}?mode=ro",uri=True);N=names(c,run)
print('party | errand given | used | tank first damage | user | other dealers | stand | seconds with damage of 30 after the stand: user / others')
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' and payload like '%\"running\"%' order by t",(run,)).fetchall():
    s=N[g][-2:];m={n[:4]:a for a,n in N.items() if n.endswith(s)}
    f={};act={}
    st=c.execute("select t from event where run_id=? and guid=? and type='chain' and t>? and payload like '%\"stand\"%' order by t limit 1",(run,m['Viad'],t)).fetchone();st=st and st[0]
    for n,a in m.items():
        r=[(x[0]-t)/1000 for x in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='done' and t between ? and ?",(run,a,t,t+90000)) if json.loads(x[1]).get('target_entry')]
        f[n]=min(r) if r else None;act[n]=len({int(x-(st-t)/1000) for x in r if st and 0<=x-(st-t)/1000<30})
    e=c.execute("select t,guid from event where run_id=? and feature='gate' and type='errand' and guid in (%s) and t>? order by t limit 1"%','.join(map(str,m.values())),(run,t)).fetchone()
    u=c.execute("select t from event where run_id=? and feature='gate' and type='use' and guid in (%s) and t>? order by t limit 1"%','.join(map(str,m.values())),(run,t)).fetchone()
    k=N[e[1]][:4] if e else 'Saed'
    o=[n for n in('Saed','Tret','Tufl') if n!=k];z=lambda v:'-' if v is None else '%.1f'%v
    print(s,'|',z(e and (e[0]-t)/1000),k,'|',z(u and (u[0]-t)/1000),'|',z(f['Viad']),'|',z(f[k]),'|',' '.join(z(f[n]) for n in o),'|',z(st and (st-t)/1000),'|',act[k],'/',' '.join(str(act[n]) for n in o))
