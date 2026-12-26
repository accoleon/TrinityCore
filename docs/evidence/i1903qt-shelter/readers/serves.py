"""serves.py DB[:RUN]..: at the start of every seek of the ridge, by straight distances times 1.25 at 7 yd/s: whether one shelter takes tank and healer in time, within 4.5 s of the wind, or none does. What creatures and ground rule out is not in the archive and not counted."""
import sys,sqlite3,json,math,os,collections as C
sys.path.insert(0,os.path.dirname(__file__))
from windlib import *
for f in sys.argv[1:]:
    f,_,R=f.partition(':'); c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=int(R or c.execute('select max(run_id) from keystone_run').fetchone()[0]); n=C.Counter(); no=[]
    for k,i,s0,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(R,)).fetchall():
        M={r:g for g,r in c.execute("select guid,role from keystone_member where keystone_run=? and role in('tank','healer')",(k,))}
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='phase' and payload like '%\"seek\"%' order by t",(R,i)).fetchall():
            p=json.loads(p); q={}
            for r in M:
                x=c.execute('select x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(R,M[r],t)).fetchone(); q[r]=x
            if not all(x and x[2] for x in q.values()): n['one is dead']+=1; continue
            if not all(past(x) for x in q.values()): n['one is before the edge']+=1; continue
            w=min(max(0 if patch(q[r],-1)==j else math.dist(q[r][:2],PATCH[j][:2])*1.25/7 for r in q) for j in range(12))-p['ms_until_wind']/1e3
            v='in time' if w<=0 else 'within 4.5 s' if w<=4.5 else 'none'
            n[v]+=1
            if v=='none': no.append((i,round((t-s0)/1e3),p['ms_until_wind'],round(math.dist(q['tank'][:2],q['healer'][:2]))))
    print(f,R,dict(n),'none: key, second, ms until the wind, yards apart',no)
