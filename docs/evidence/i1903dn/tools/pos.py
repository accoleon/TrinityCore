import sqlite3,sys,math,json
db,inst,t0=sys.argv[1],int(sys.argv[2]),float(sys.argv[3])
q=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
s0=q.execute("select started_ms from keystone_run where instance_id=? order by id desc limit 1",(inst,)).fetchone()[0]
t=s0+int(t0*1000)
R=q.execute("select u.low,u.entry,u.name,x/100.,y/100.,z/100.,hp,flags from creature_sample c join unit u on u.id=c.unit where instance_id=? and t between ? and ? group by unit",(inst,t-600,t+600)).fetchall()
e=[r for r in R if r[1]==245567]
for r in R: print(r[0],r[1],r[2],"%.1f %.1f %.1f"%r[3:6],r[6],"flags",r[7],["%.0f"%math.hypot(r[3]-a[3],r[4]-a[4]) for a in e])
