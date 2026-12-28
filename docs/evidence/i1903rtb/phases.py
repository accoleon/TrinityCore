import sqlite3,json,sys
from collections import defaultdict
db,out=sys.argv[1],sys.argv[2:]
c=sqlite3.connect(db)
for kid,inst,party,route,t0,forces,res in c.execute("select id,instance_id,party,route,started_ms,forces,result from keystone_run order by route,id").fetchall():
    if out and route not in out: continue
    tank=c.execute("select name from keystone_member where keystone_run=? and role='tank'",(kid,)).fetchone()
    print('##',kid,inst,party,route,tank,forces,res)
    for t,p in c.execute("select t,payload from event_row where subsystem='Group' and feature='phase' and instance_id=? order by t",(inst,)):
        p=json.loads(p)
        if p['group']!=party: continue
        print('  %6.0f %-8s %d %-22s %s->%s %ss ch%s cr%s fi%s un%s dead%s yd%.0f %s'%((t-t0)/1000,p['result'],p['phase'],p['name'],p.get('from'),p.get('to'),round(p.get('seconds',0)),p.get('chain'),p.get('creatures'),p.get('fighting'),p.get('undrawn'),p.get('dead'),p.get('place_yd',0),''))
