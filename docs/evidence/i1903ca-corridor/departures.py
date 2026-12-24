# departures of the tank from the corridor, by reason and place; steps outside per phase
import sqlite3,json,sys
from collections import Counter
db,run=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
tot=Counter()
for kid,t0,g,nm in c.execute("select k.id,k.started_ms,m.guid,m.name from keystone_run k join keystone_member m on m.keystone_run=k.id and lower(m.role) like 'tank%' where k.run_id=?",(run,)).fetchall():
    C=Counter(); out=[]; last=None
    for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='route' and type='corridor' and t between ? and ? order by t",(run,g,t0,t0+420000)):
        p=json.loads(p)
        if p['result']=='left': last=(p['reason'],round((t-t0)/1000),round(p['x']-4000),round(p['y']+5000)); C[p['reason']]+=1
        elif last: out.append(last+(round(p['ms']/1000),)); last=None
    if last: out.append(last+('open',))
    tot+=C; print(nm,dict(C),[o for o in out if o[0] in('unplanned','no_way','errand')])
print(dict(tot))
