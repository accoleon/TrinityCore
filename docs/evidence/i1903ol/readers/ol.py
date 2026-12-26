# each key's first gather: the stop, when 0.8 of the pack stands within 8 yd of the tank, where the tank turned back to it, Purifying Brews in the draw and creatures slowed by its keg;
# `near` row: creatures within 8 yd by second of the key
import sqlite3,json,sys,math,statistics as S,collections as C
from sim import load,state,at
db=sys.argv[1]; print('#',sys.argv[2] if len(sys.argv)>2 else db)
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
A=C.defaultdict(list); K2=C.defaultdict(list); Z=C.defaultdict(list)
for k in load(db):
    rt,inst,stood,op,T,U=k; st,ki=d.execute('select started_ms,id from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone()
    q=next((h/2 for h in range(-3,45) if (lambda o:o and sum(x[1]<=8 for x in o)>=.8*len(o))(state(k,stood+h*500))),None)
    ch=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='chain' and t between ? and ? order by t",(run,inst,st,stood+500))]
    m=next((j for t,j in ch if j['result']=='meets'),None); none=[j for t,j in ch if j['result']=='meets_none']
    u=','.join(map(str,U)); sl=d.execute(f'select count(distinct target) from damage_done where instance_id=? and spell=196733 and target in({u}) and t<?',(inst,stood)).fetchone()[0]
    s=(stood-st)/1000; v=q if q is not None else 22.0; A[rt].append(v); K2[rt].append(s+v); Z[rt].append(s)
    print(f" {inst} {rt[4:]} stop {s:.1f} 0.8 near +{v} (key {s+v:.1f}) slowed in the draw {sl} |",f"meets: walk {m['walk_yd']:.0f} yd, closes {m['closes_sec']:.1f} s for {m['place_sec']:.1f} at the place, {m['place_yd']:.0f} yd from it" if m else f'no meeting {none}')
for rt in A: print('==',rt,'stop',round(S.median(Z[rt]),1),'0.8 near after the stop: median',S.median(A[rt]),sorted(A[rt]),'by key second',round(S.median(K2[rt]),1))
