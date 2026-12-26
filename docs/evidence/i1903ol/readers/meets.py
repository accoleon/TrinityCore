# each meeting before the first stop: the seconds the rule expected from its decision until 0.8 of the pack was near, beside the seconds it took (state of sim.py), and the walk
import sqlite3,json,sys,statistics as S
from sim import load,state
db=sys.argv[1]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; E=[]
for k in load(db):
    rt,inst,stood,op,T,U=k; st,=d.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone()
    m=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='chain' and payload like '%\"meets\"%' and t between ? and ? order by t",(run,inst,st,stood))]
    if not m: continue
    t,j=m[-1]; q=next((h/2 for h in range(-3,45) if (lambda o:o and sum(x[1]<=8 for x in o)>=.8*len(o))(state(k,stood+h*500))),22.)
    real=(stood-t)/1000+q; E.append(real-j['closes_sec']); print(inst,rt,f"expected {j['closes_sec']:.1f} s, took {real:.1f} s (walk {(stood-t)/1000:.1f}, then {q})")
print('median excess',round(S.median(E),1),'s over',len(E))
