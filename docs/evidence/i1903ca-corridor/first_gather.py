# first gather: stand, clear, next walk plan, and who is late
import sqlite3,sys,json
db,run=sys.argv[1],int(sys.argv[2]);c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
for kid,t0,inst,g,n in c.execute("select k.id,k.started_ms,k.instance_id,m.guid,m.name from keystone_run k join keystone_member m on m.keystone_run=k.id and lower(m.role) like 'tank%' where k.run_id=?",(run,)).fetchall():
    o=[]
    for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='pull' and type in('chain','pull','walk_plan','route_pull','patrol_wait') and t between ? and ? order by t",(run,g,t0,t0+230000)):
        p=json.loads(p);r=p.get('result')
        if (ty=='chain' and r in('begin','stand','gathered','nothing_to_gather')) or (ty=='pull' and r in('pulling','cleared')) or ty=='route_pull' or ty=='patrol_wait':
            o.append(f"{(t-t0)/1000:.0f}{ty[:3]}:{(r or '')[:7]}{str(p.get('spawn_id') or '')[-3:]}{('w%d'%p['kills']) if 'kills' in p else ''}")
    k=c.execute("select (end_ms-?)/1000,substr(u.name,1,6) from creature_combat x join unit u on u.id=x.unit where run_id=? and instance_id=? and end_by='killed' and end_ms<? and u.name!='Timid Treehopper' order by end_ms",(t0,run,inst,t0+200000)).fetchall()
    print(n[-2:],' '.join(o)); print('    kills',len(k),[a for a,b in k])
