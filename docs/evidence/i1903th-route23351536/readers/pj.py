import sqlite3,json
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903th/logs/worldserver/bots-events.sqlite?mode=ro',uri=True,timeout=20); run=c.execute("select max(run_id) from run").fetchone()[0]
S=dict(c.execute("select km.guid,km.spec from keystone_member km"))
for i,inst,st in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by 2",(run,)).fetchall():
    r=c.execute("select cc.unit,cc.begin_ms,cc.begin_x,cc.begin_y from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.guid like '%00000000BB' and u.entry=245855",(run,inst)).fetchone()
    if not r: print(inst,'not fought'); continue
    u,b,x,y=r
    print(inst,round((b-st)/1000,1),(round(x),round(y)),'blows',[(S.get(g),sp,t-b) for g,sp,t in c.execute("select guid,spell,t from damage_done where run_id=? and instance_id=? and target=? order by t limit 2",(run,inst,u))],'pack near',c.execute("select u.name,round(sqrt((s.x/100.0-?)*(s.x/100.0-?)+(s.y/100.0-?)*(s.y/100.0-?))) d from creature_sample s join unit u on u.id=s.unit where s.instance_id=? and s.run_id=? and s.t between ? and ? and s.unit<>? order by d limit 2",(x,x,y,y,inst,run,b-1000,b+100,u)).fetchall())
