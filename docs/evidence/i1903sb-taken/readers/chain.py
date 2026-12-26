import sqlite3,json,sys
T='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
P={'rt':T+'rt.sqlite','rl':'rl.sqlite','rm':'rm.sqlite'}
p=P.get(sys.argv[1],sys.argv[1]); a,b=float(sys.argv[3]),float(sys.argv[4])
d=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
for k in map(int,sys.argv[2].split(',')):
    i,st,rn=d.execute('select instance_id,started_ms,run_id from keystone_run where id=?',(k,)).fetchone()
    for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and feature='pull' and type not in('stand_pack') order by t",(rn,i,st+a*1000,st+b*1000)):
        j=json.loads(p); [j.pop(x,None) for x in('group','instance_id','chain','units','pack','waypoints')]
        print(k,round((t-st)/1000,2),ty,json.dumps(j)[:int(sys.argv[5]) if len(sys.argv)>5 else 330])
