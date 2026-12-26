import sqlite3,json,sys
db,route,inst,spec,A,B=sys.argv[1:4]+[int(sys.argv[4])]+[float(v) for v in sys.argv[5:7]]; skip=set(sys.argv[7].split(',')) if len(sys.argv)>7 else set()
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
ki,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone(); g=d.execute('select guid from keystone_member where keystone_run=? and spec=?',(ki,spec)).fetchone()[0]
for t,f,ty,x,y,p in d.execute('select t,feature,type,x,y,payload from event_row where run_id=? and guid=? and t between ? and ? order by t,id',(run,g,st+A*1000,st+B*1000)):
    if f in skip or f+'.'+ty in skip: continue
    j=json.loads(p); s=','.join(f'{k}={round(v,1) if isinstance(v,float) else v}' for k,v in j.items() if v not in(None,'',0,False) and k not in('chain','party','order','name','seq'))
    print(f'{(t-st)/1000:.1f} ({x or 0:.0f},{y or 0:.0f}) {f}.{ty} {s[:210]}')
