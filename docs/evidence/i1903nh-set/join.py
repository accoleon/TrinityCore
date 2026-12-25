import sqlite3,json,sys
f,run=sys.argv[1],int(sys.argv[2]); W=sys.argv[3].split(',')
c=sqlite3.connect('file:%s?mode=ro'%f,uri=True)
for k,inst,st,rt in c.execute("select id,instance_id,started_ms,route from keystone_run where run_id=?",(run,)).fetchall():
    mem=c.execute("select guid,name,role from keystone_member where keystone_run=?",(k,)).fetchall()
    key=sorted(n[-2:] for _,n,_ in mem)[0]
    if W!=['*'] and key not in W: continue
    print('==',key,inst,rt)
    rows=c.execute("select q.begin_ms,q.begin_x,q.begin_y,q.end_ms,q.end_by,q.reason,u.entry,u.low,u.id,u.name,q.begin_hp,q.max_hp from creature_combat q join unit u on u.id=q.unit where q.instance_id=? and q.run_id=? and q.begin_ms between ? and ? order by begin_ms",(inst,run,st,st+260000)).fetchall()
    for r in rows: print(round((r[0]-st)/1000,1),r[6],r[9],'low',hex(r[7]),'at',round(r[1]),round(r[2]),'end',r[3] and round((r[3]-st)/1000,1),r[4],r[5],'hp',r[10],'/',r[11])
