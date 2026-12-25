# at each spend of a planned cooldown 5 to 75 s before the ridge gather: whether the open fight passes (chance), its creatures and the ridge gather's, and the projected start. usage: larger.py DB RUN
import sqlite3,sys,json,pickle,collections as C
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); N=C.Counter(); BIG={121471:'Shadow Blades',107574:'Avatar',167105:'Colossus Smash',227847:'Bladestorm'}
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x or not x['b'][3]: continue
    a=st+x['b'][3]*1000
    cap=[(t,j) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='capacity' and t between ? and ?",(run,inst,a-240000,a)) for j in [json.loads(p)] if 'proj_death_chance' in j]
    sch=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='controller' and type='burst_schedule' and t between ? and ? order by t",(run,inst,a-240000,a))]
    if '-v' in sys.argv and inst==1: print({k:v for k,v in (cap[-1][1] if cap else {}).items()}); print(json.dumps({})  if sch else 'no schedule rows')
    for t,s in d.execute("select t,json_extract(payload,'$.spell') from event_row where run_id=? and instance_id=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,inst,a-75000,a-5000)).fetchall():
        if s not in BIG: continue
        c=[j for q,j in cap if q<=t and j.get('result') not in('incoming',)]; c=c[-1] if c else {}
        fighting=d.execute("select count(distinct q.unit) from creature_combat q join unit u on u.id=q.unit where q.run_id=? and q.instance_id=? and u.entry<>246591 and q.begin_ms<=? and (q.end_ms is null or q.end_ms>=?)",(run,inst,t,t)).fetchone()[0]
        chance=c.get('proj_death_chance'); print(route,inst,BIG[s],round((t-a)/1000),'| last capacity',c.get('result'),'forced',c.get('forced'),'chance',chance,'taken',c.get('taken') or c.get('creatures'),'| fighting',fighting)
        N[BIG[s],'chance over .20' if (chance or 0)>.2 else 'passes']+=1
for k,v in sorted(N.items()): print(v,k)
print(d.execute("select count(*),sum(json_extract(payload,'$.result')='keep') from event_row where run_id=? and type='burst_schedule'",(run,)).fetchone())
