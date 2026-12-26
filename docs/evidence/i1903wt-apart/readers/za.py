import sqlite3,json,sys
db,lab,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]);pat=sys.argv[5:] 
c=sqlite3.connect(f'file:{db}/{db}.sqlite?mode=ro',uri=True)
for kid,ins,s,run in c.execute('select id,instance_id,started_ms,run_id from keystone_run').fetchall():
    M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
    if not next(iter(M.values()))[0].endswith(lab): continue
    for t,g,f,ty,p in c.execute('select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t',(run,ins,s+lo*1000,s+hi*1000)):
        if pat and not any(x==f or x==f+'/'+ty for x in pat): continue
        d=json.loads(p);print(round((t-s)/1000,2),M.get(g,('?',g,''))[1],f+'/'+ty,{k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k not in('group','instance','party','by','map','actor','order_id','key','run')})
