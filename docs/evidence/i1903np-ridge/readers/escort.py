# the movement claims of UpdateCasterEscort: holds, seconds, and the holder's distance to the tank at the end. usage: escort.py DB RUN
import sys,sqlite3,json,collections as C,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); R=C.defaultdict(list)
for i,kr in d.execute("select instance_id,id from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(s,r) for g,s,r in d.execute("select guid,spec,role from keystone_member where keystone_run=?",(kr,))}; t=[g for g in M if M[g][1]=='tank'][0]
    for tt,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='owner' and type='release' and payload like '%UpdateCasterEscort%'",(run,i)):
        if g not in M: continue
        f=lambda q,z:d.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,q,z)).fetchone()
        h=json.loads(p)['held_ms']; a,b,c=f(g,tt),f(t,tt),f(g,tt-h)
        if a and b and c: R[M[g][0]].append((h/1000,((a[0]-b[0])**2+(a[1]-b[1])**2)**.5/100,((a[0]-c[0])**2+(a[1]-c[1])**2)**.5/100))
n=d.execute("select count(*) from keystone_run where run_id=?",(run,)).fetchone()[0]
for s,v in sorted(R.items(),key=lambda z:-sum(x[0] for x in z[1])): print(s,len(v),'holds',round(sum(x[0] for x in v)),'s; median yd to tank at the end',round(S.median(x[1] for x in v)),'over 25 yd',sum(x[1]>25 for x in v),'median walked',round(S.median(x[2] for x in v)))
