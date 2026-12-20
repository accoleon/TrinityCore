#!/usr/bin/env python3
"""Chain 21 (route pull 10) of one party per row: the tank's pull.chain / secure / walk_plan / approach rows and its movement
abilities from the chain's begin, 70 s. Usage: gather_timeline.py DB RUN SUFFIX [CHAIN]"""
import sqlite3,json,sys
db=sys.argv[1]; run=int(sys.argv[2]); suf=sys.argv[3]; chain=int(sys.argv[4]) if len(sys.argv)>4 else 21
con=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
rows=con.execute("select e.t,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name=? order by e.t",(run,"Viadok"+suf)).fetchall()
c0=None
for t,f,ty,p in rows:
    d=json.loads(p) if p and p.startswith('{') else {}
    if f=='pull' and ty=='chain' and d.get('chain')==chain and d.get('result')=='begin' and c0 is None: c0=t; print('BEGIN',p[:300])
    if c0 is None: continue
    if t-c0>70000: break
    if (f=='pull' and ty in('chain','secure','walk_plan','approach')) or ty=='move_ability' or ty=='died':
        print(round((t-c0)/1000,1),ty,{k:(round(d[k],1) if isinstance(d[k],float) else d[k]) for k in d if k in('result','why','name','spawn_id','distance','order','leg','legs','unheld','tank_hp_pct','waypoints_n','hold','spell','members','not_joined','fighting','near','tried','kind','walk_yd')})
