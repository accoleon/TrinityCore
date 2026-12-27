"""kelg.py ARCHIVE: the Rogue killed by Arc Lightning in party kelg of i1903xf (tables/kelg-xf.txt)."""
import sqlite3,json,math
c=sqlite3.connect('file:'+__import__('sys').argv[1]+'?mode=ro',uri=True)
ks=c.execute("select k.id,k.run_id,k.instance_id,k.started_ms,k.route,group_concat(m.guid),group_concat(m.name),group_concat(m.spec) from keystone_run k join keystone_member m on m.keystone_run=k.id group by k.id having group_concat(m.name) like '%kelg%'").fetchall()
print(ks); N={}
for k,run,inst,s,route,g,n,sp in ks:
    gs=list(map(int,g.split(',')));N=dict(zip(gs,n.split(',')))
    a,b=s+1535000,s+1563000
    for r in c.execute("select u.low,u.entry,b.begin_ms,b.end_ms,b.end_by from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and b.begin_ms<? and coalesce(b.end_ms,1e15)>?",(run,inst,b,a)): print('combat',r[0],r[1],(r[2]-s)/1000,r[3] and (r[3]-s)/1000,r[4])
    for t,ty,gg,p in c.execute("select t,type,guid,payload from event_row where run_id=? and t between ? and ? order by t",(run,a,b)):
        q=json.loads(p)
        if gg in gs or q.get('instance_id')==inst:
            if ty in('enemy_cast','enemy_cast_begin','enemy_cast_end','interrupt_outcome','kick_unassigned','kick_refused','kick_blocked','stop_order','stop_cast','died','defensive_order','external_wait') or (ty=='order'): 
                if ty in('enemy_cast','enemy_cast_begin') and q.get('caster_entry')!=245139: continue
                print(round((t-s)/1000,2),ty,N.get(gg,''),str({x:y for x,y in q.items() if x in('caster_entry','caster_guid','spell','cast_id','why','state','kind','bot','target_entry','killer_entry','result','cost','reason','target_guid')})[:260])
    for m in gs:
        print(N[m],[(round((t-s)/1000,1),x//100,y//100,z//100,round(h)) for t,x,y,z,h in c.execute("select t,x,y,z,hp from member_sample where guid=? and run_id=? and t between ? and ? order by t",(m,run,b-9000,b))][::3])
