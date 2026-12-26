"""What the wearer struck and cast before the strike that woke the patrol: CAUSE rows of the 0.5 s before it (7 s for the Venomfang Burst)."""
import sqlite3,sys,json
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
U={i:(e,n,g[-6:]) for i,g,e,n in c.execute("select id,guid,entry,name from unit")}
for lab,name,at,back in (('xb','Morvikxb',128.434,1.0),('xf','Mogrunxf',118.606,1.0),('xh','Morvikxh',119.651,7.5),('xh','Morvikxh',121.1,1.0)):
    k,inst,st=c.execute("select k.id,k.instance_id,k.started_ms from keystone_run k join keystone_member m on m.keystone_run=k.id where m.name=?",(name,)).fetchone()
    g,=c.execute("select guid from keystone_member where name=? and keystone_run=?",(name,k)).fetchone();T=st+at*1000
    print("==",name,at)
    for t,sp,tg,am,ab,kd,src in c.execute("select t,spell,target,amount,absorbed,kind,source from damage_done where guid=? and t between ? and ? order by t,id",(g,T-back*1000,T+60)):
        p=c.execute("select x/100.0,y/100.0 from creature_sample where instance_id=? and unit=? order by abs(t-?) limit 1",(inst,tg,t)).fetchone()
        print("  blow",round((t-st)/1000,3),sp,('melee','spell','periodic','other')[kd or 0],U[tg],am,ab,p and tuple(round(q) for q in p),'by',U.get(src))
    for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and feature in ('rotation','pull','interrupt','timeline') order by t",(g,T-min(back,7.5)*1000-600,T+60)):
        if ty in('cast','cast_verified','draw','stop_cast','kick','gather_speed') : print("  cast",round((t-st)/1000,3),f,ty,p[:230])
