import sqlite3,json,sys
c=sqlite3.connect(sys.argv[1])
for kid,inst,party,route,t0 in c.execute("select id,instance_id,party,route,started_ms from keystone_run order by route,id").fetchall():
    print('##',kid,route)
    for t,ty,p in c.execute("select t,type,payload from event_row where feature='passage' and subsystem='Group' and instance_id=? order by t",(inst,)):
        d=json.loads(p)
        if ty in('member',) and d.get('result')=='passed': continue
        for q in('group','instance_id'): d.pop(q,None)
        print('  %.0f %s %s'%((t-t0)/1000,ty,' '.join('%s=%s'%(k,round(v,1) if type(v) is float else v) for k,v in d.items())[:300]))
