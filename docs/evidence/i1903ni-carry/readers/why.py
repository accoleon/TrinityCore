import sqlite3,json,sys
s,inst=sys.argv[1],int(sys.argv[2]); d=sqlite3.connect(s+'.db')
st=d.execute("select started_ms from keystone_run where run_id=(select max(run_id) from keystone_run) and instance_id=?",(inst,)).fetchone()[0]
a,b=[st+int(x)*1000 for x in sys.argv[3:5]]
feat=sys.argv[5].split(',') if len(sys.argv)>5 else None
last={}
for t,g,f,ty,p in d.execute("select t,guid,feature,type,payload from event_row where instance_id=? and subsystem='Group' and t between ? and ? order by t",(inst,a,b)):
    if feat and f'{f}.{ty}' not in feat and f not in feat: continue
    j=json.loads(p); [j.pop(k,0) for k in('group','instance_id','key_level')]
    k=(f,ty,json.dumps(j)[:120])
    if last.get(k,0)>t-1500: continue
    last[k]=t
    print(round((t-st)/1000,1),f,ty,json.dumps(j)[:int(sys.argv[6]) if len(sys.argv)>6 else 420])
