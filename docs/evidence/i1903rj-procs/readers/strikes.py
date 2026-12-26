"""Strikes of a member's spell on a creature that did not fight yet, over archives: the area_hit rows (first hit that opens a creature).
strikes.py NAME=DB..."""
import sqlite3,sys,json,collections as C
T=C.Counter();D=C.defaultdict(list);K=0
for a in sys.argv[1:]:
    n,p=a.split('=');c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
    keys={i:(k,s) for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=(select max(run_id) from keystone_run)')}
    K+=len(keys)
    for i,t,g,pl in c.execute("select instance_id,t,guid,payload from event_row where feature='pull' and type='area_hit' and run_id=(select max(run_id) from keystone_run)"):
        j=json.loads(pl)
        if i not in keys: continue
        k,s=keys[i]; T[(j['spell'],j['role'],j['in_combat'])]+=1
        D[(j['spell'],j['role'],j['in_combat'])].append((n,k,round((t-s)/1000,1),j['entry'],j['target'][:20],j['spawn_id'],round(j['caster_yd'],1),round(j['tank_yd'],1),j['radius'],j['caster'],j['pet'],j['pack']))
print('keys',K)
for q,v in T.most_common(): print(v,q,D[q][:4])
