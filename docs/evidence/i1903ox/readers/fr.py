import sqlite3
c=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/os.sqlite?mode=ro',uri=True)
K={i:s for i,s in c.execute("select instance_id,started_ms from keystone_run where run_id=2")}
last={}
for t,i,u,x,y,hp,n in c.execute("select t,instance_id,unit,x/100.0,y/100.0,hp,u.name from creature_sample s join unit u on u.id=s.unit where run_id=2 and spell=1309919 order by t"):
    if t-last.get(u,0)>4000: print(i,round((t-K[i])/1e3,1),n,round(x),round(y),hp)
    last[u]=t
