"""Strikes to second 420 that opened a creature not in the pull's pack, by spell and role, over archives. strikes_early.py UNTIL NAME=DB..."""
import sqlite3,sys,json,collections as C
T=C.Counter();X=C.defaultdict(C.Counter);K=0
for a in sys.argv[2:]:
    n,p=a.split('=');c=sqlite3.connect(f'file:{p}?mode=ro',uri=True);R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall():
        K+=1
        for g,pl in c.execute("select guid,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='area_hit' and t<?",(R,i,s+float(sys.argv[1])*1000)):
            j=json.loads(pl);T[(j['spell'],j['role'])]+=1;X[(j['spell'],j['role'])][n]+=1
print('keys',K,'until',sys.argv[1])
for q,v in T.most_common(): print(v,*q,dict(X[q]))
