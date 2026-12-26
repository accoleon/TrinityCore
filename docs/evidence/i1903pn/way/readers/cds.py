# the tank's and healer's cooldown casts of a key on the way The Hoardmonger -> Sentinel, seconds after the boss's death.  cds.py DB RUN|0 ROUTE [INSTANCE]
import sqlite3,sys,json
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); route=sys.argv[3]
for rid,i,st,lab in d.execute("select run_id,instance_id,started_ms,id from keystone_run where route=? order by instance_id",(route,)).fetchall():
    if run and rid!=run or len(sys.argv)>4 and i!=int(sys.argv[4]): continue
    q=d.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241812 and killer is not null",(rid,i)).fetchone()[0]
    if not q: continue
    print('key',i,'boss dead',round((q-st)/1000))
    for g,n,ro in d.execute("select guid,name,role from keystone_member where keystone_run=?",(lab,)).fetchall():
        if ro not in('tank','healer'): continue
        o={}
        for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and guid=? and feature='cooldown' and type='cast' and t between ? and ? order by t",(rid,i,g,q-3000,q+900000)):
            j=json.loads(p); o.setdefault((j.get('spell') or j.get('spell_id'),j.get('name')),[]).append(round((t-q)/1000))
        print(' ',n,ro); [print('    ',k,v) for k,v in sorted(o.items(),key=lambda x:str(x[0]))]
