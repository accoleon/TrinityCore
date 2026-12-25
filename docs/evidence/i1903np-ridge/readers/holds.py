# shelter 'leave' rows: what the wind held back. usage: holds.py DB RUN
import sys,sqlite3,json
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for i,t,p in d.execute("select e.instance_id,(e.t-k.started_ms)/1000.0,payload from event_row e join keystone_run k on k.run_id=e.run_id and k.instance_id=e.instance_id where e.run_id=? and e.feature='shelter' and e.type in('leave','entry') order by e.instance_id,e.t",(run,)):
    j=json.loads(p); print(i,round(t),{k:v for k,v in j.items() if k not in('group','instance_id','name','phase')})
