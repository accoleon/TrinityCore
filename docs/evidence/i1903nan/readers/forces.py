"""DB KEYS: forces counted per 60 s, and which creature spawns with forces each key killed that the others did not."""
import sqlite3,sys,json,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); runs=d.execute('select instance_id,max(started_ms) from keystone_run group by 1 order by 1').fetchall()
K={}; F={}
for k in sys.argv[2]:
    i,s0=runs[ord(k)-97]; e2=C.Counter(); row=[]
    for t,p in d.execute("select t,payload from event_row where instance_id=? and t>=? and feature='run' and type='keystone_forces' order by t",(i,s0)):
        q=json.loads(p); e2[(q['entry'],q['added'])]+=1; row.append(((t-s0)/1000,q['forces'],q['entry']))
    F[k]=(e2,row); K[k]={}
    for t,p in d.execute("select t,payload from event_row where instance_id=? and t>=? and subsystem='Group' and type='kill' order by t",(i,s0)):
        q=json.loads(p)
        if q.get('spawn_id'): K[k][q['spawn_id']]=((t-s0)/1000,q['entry'],q['name'])
for k in F:
    print(k,'forces at',' '.join('%d:%d'%(m,max([f for t,f,_ in F[k][1] if t<=m] or [0])) for m in range(100,1900,100)))
all_=set().union(*K.values())
for s in sorted(all_,key=lambda s:min(K[k][s][0] for k in K if s in K[k])):
    if any(s not in K[k] for k in K): print(s,[next(K[k][s][1:] for k in K if s in K[k])],{k:round(K[k][s][0]) if s in K[k] else None for k in K})
