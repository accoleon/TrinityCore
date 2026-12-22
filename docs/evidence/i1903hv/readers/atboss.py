# staged first pulls: was the haste ready at the boss and was it cast
import sqlite3,sys,json,collections as C
db,runs=sys.argv[1],sys.argv[2].split(',')
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
for r in runs:
    n=C.Counter()
    for i,inst,o,z,res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and name like '%Hoard%' order by opened_ms",(r,)):
        gs=[g for g, in c.execute("select guid from encounter_player where encounter=?",(i,))]; q=','.join(map(str,gs))
        L=[(round((t-o)/1000),json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and type='lust_schedule' and t between ? and ?",(r,o-1500,z))]
        cast=[round((t-o)/1000) for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and feature='controller' and type='keystone_lust' and t between ? and ?",(r,o-900000,z))]
        ready=[(s,d['result']) for s,d in L if d['result']!='not_ready']
        mh,h1=c.execute("select max_health,health_end from encounter_target where encounter=? and entry=241812",(i,)).fetchone()
        print(r,i,res,round((z-o)/1000),'left',round(100*h1/mh),'ready rows',ready,'first row',(L[0][0],round(L[0][1]['ready_in_s'])) if L else None,'ordered',cast)
