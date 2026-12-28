import sqlite3
P='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
# every Earth Bolt aimed at or landed on the Arms Warrior: left to reflect? reflected? 23920 up/pressed when
for db in('zba','zbb','zbc','zbd'):
  c=sqlite3.connect(f'file:{P}{db}.sqlite?mode=ro',uri=True)
  tot=0;ref=0;n=0
  for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run").fetchall():
    g,=c.execute("select guid from keystone_member where keystone_run=? and spec=71",(k,)).fetchone()
    for t,hr,mh,o,kl in c.execute("select t,health_removed,max_hp,outcome,killed from damage_taken where guid=? and instance_id=? and spell=1241214 order by t",(g,i)).fetchall():
      if o=='reflect': ref+=1;continue
      n+=1
      au=c.execute("select t,what,duration_ms from member_aura where guid=? and spell=23920 and t between ? and ? order by t",(g,t-26000,t+3000)).fetchall()
      left=c.execute("select t from event_row where guid=? and type='kick_left_to_reflect' and t between ? and ?",(g,t-4000,t)).fetchall()
      rf=c.execute("select t,spell from damage_taken where guid=? and outcome='reflect' and t between ? and ?",(g,t-26000,t+2000)).fetchall()
      print(db,'a'+chr(96+i),round((t-s)/1000,1),f"{100*(hr or 0)//mh}%",'KILLED' if kl else '','aura',[(round((x-t)/1000,1),w) for x,w,d in au],'left',[round((x[0]-t)/1000,1) for x in left],'reflected',[(round((x-t)/1000,1),sp) for x,sp in rf])
  print(db,'landed',n,'reflected',ref)
