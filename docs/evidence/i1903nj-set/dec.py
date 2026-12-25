import sqlite3,json,sys
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2])
for i,s,rt in c.execute('select instance_id,started_ms,route from keystone_run where run_id=? and route like ? order by route,instance_id',(run,'%'+sys.argv[3]+'%')).fetchall():
    n=c.execute('select min(substr(name,-2)) from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?',(run,i)).fetchone()[0]
    print('==',n,i,rt)
    for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and type in ('capacity','leftover') and t<? order by t",(run,i,s+130000)).fetchall():
        d=json.loads(p)
        if ty=='capacity' and '"decide"' in p: print(round((t-s)/1000,1),'decide',{k:d.get(k) for k in ('route_pulls','chosen','beside','proj_death_chance','proj_kill_s','whole_deaths','parts_deaths','whole_kill','spare_s','party_heal','d1','reason','parts','part_ends','extra_s','refused','limit','scale') if k in d})
        elif ty=='leftover': print(round((t-s)/1000,1),'leftover',{k:d[k] for k in ('result','reason','beside_yd','fighting','why') if k in d})
