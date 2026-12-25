# the ridge Avatar (spawn 12195086): its combats per key and how each ended. usage: tries.py DB RUN
import sys,sqlite3,json
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); n=ok=0
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    g={json.loads(p)['guid'] for p, in d.execute("select payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' and payload like '%12195086%'",(run,inst)) if json.loads(p)['spawn_id']==12195086}
    q=[r for x in g for r in d.execute("select c.begin_ms,c.end_ms,0,c.end_hp from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.guid=? order by c.begin_ms",(run,inst,x))] if g else []
    n+=1; one=len(q)==1 and q[0][3]<=0; ok+=one
    print(route,inst,'first try' if one else 'RESET',[(round((a-st)/1000),round(((b or a)-st)/1000),e) for a,b,_,e in q])
print('first try',ok,'of',n)
