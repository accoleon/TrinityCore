import sqlite3
d=sqlite3.connect('file:../db/live.sqlite?mode=ro',uri=True)
for k in range(1,17):
    rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    now=d.execute('select max(t) from member_sample where run_id=? and instance_id=?',(rn,i)).fetchone()[0]
    g=[]
    for b,e in sorted((b,e or now) for b,e in d.execute("select c.begin_ms,c.end_ms from creature_combat c where run_id=? and instance_id=?",(rn,i))):
        if g and b<=g[-1][1]+1500: g[-1][1]=max(g[-1][1],e); g[-1][2]+=1
        else: g.append([b,e,1])
    print(k,round((now-st)/1000),[(round((a-st)/1000),round((b-st)/1000),n) for a,b,n in g if n>1])
