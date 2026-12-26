import sqlite3,json,sys
db,inst,A,B=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
SP={65:'Holy',268:'Brew',62:'Arcane',261:'Sub',266:'Demo'}
for inst in inst.split(','):
    ki,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone(); M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall())
    print('== key',inst)
    for t,g,f,ty,x,y,p in d.execute("select t,guid,feature,type,x,y,payload from event_row where run_id=? and instance_id=? and t between ? and ? and subsystem='Group' and feature in('pull','burst') and type not in('open_refused') order by t,id",(run,inst,st+A*1000,st+B*1000)):
        j=json.loads(p); s=','.join(f'{k}={round(v,1) if isinstance(v,float) else v}' for k,v in j.items() if v not in(None,'',0,False) and k not in('group','instance_id'))
        print(f'{(t-st)/1000:.1f} {SP.get(M.get(g),g)} ({x or 0:.0f},{y or 0:.0f}) {f}.{ty} {s[:int(sys.argv[5]) if len(sys.argv)>5 else 200]}')
