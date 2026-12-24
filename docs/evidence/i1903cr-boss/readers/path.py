import sqlite3,json,math,sys
db,inst=sys.argv[1],int(sys.argv[2])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); R=c.execute("select max(run_id) from keystone_run").fetchone()[0]
b=c.execute("select min(begin_ms) from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and u.entry=241812",(R,inst)).fetchone()[0]
g,t0=c.execute("select guid,t from event_row where run_id=? and instance_id=? and type='leftover' and payload like '%\"overlap\"%' and t<? order by t desc limit 1",(R,inst,b)).fetchone()
s=c.execute("select t,x/100.,y/100.,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t",(R,g,t0-1000,b+600)).fetchall()
print([(round((t-b)/1000,1),round(x),round(y),sp) for t,x,y,sp in s])
u=c.execute("select x/100.,y/100. from creature_sample cs join unit u on u.id=cs.unit where run_id=? and instance_id=? and u.entry=241812 order by t limit 1",(R,inst)).fetchone(); print('boss',u)
for t,ty,f,p in c.execute("select t,type,feature,payload from event_row where run_id=? and guid=? and t between ? and ? and (feature in('steer','avoid','door') or type in ('order','walk_plan','plan')) order by t",(R,g,t0-200,b)):
    print(round((t-b)/1000,1),f,ty,p[:230])
