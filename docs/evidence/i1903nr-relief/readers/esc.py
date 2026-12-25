import sqlite3,sys,json
for db,run in((sys.argv[1],sys.argv[2]),(sys.argv[3],sys.argv[4])):
    c=sqlite3.connect('file:%s?mode=ro'%db,uri=True); print('##',db)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
        n=c.execute('select substr(name,-2) from keystone_member where keystone_run=?',(k,)).fetchone()[0]
        O={}
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? and payload like '%\"role\":\"escort\"%'",(run,i,s,s+130000)):
            d=json.loads(p); o=O.setdefault(d['order_id'],[(t-s)/1000,None,d['bot'],d['target_entry'],d['target_guid'],'']); o[1]=(t-s)/1000; o[5]=d['state']+('/'+d.get('closed_by','') if d.get('closed_by') else '')
        w=[round((t-s)/1000,1) for t, in c.execute("select t from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"opened\"%' and t between ? and ?",(run,i,s,s+130000))]
        print(rt,n,'bursts',w,' '.join('%.0f-%.0f %s>%s#%s %s;'%(a,b,x,e,g,st) for a,b,x,e,g,st in O.values()))
