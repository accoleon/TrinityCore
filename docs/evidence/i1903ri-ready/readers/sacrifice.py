import sqlite3,json
W='/home/accoleon/wowmidnight-runtime/evidence/i1903ri-ready/work/'
for db,runs in (('ri',[4]),('qp',[3]),('qx',[3]),('qz',[3]),('ra',[3])):
  d=sqlite3.connect(f'file:{W}{db}.sqlite?mode=ro',uri=True); n=w=0
  for run in runs:
    for k,i,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
      for g, in d.execute('select guid from keystone_member where keystone_run=? and spec=65',(k,)).fetchall():
        for t, in d.execute("select t from event_row where run_id=? and instance_id=? and guid=? and type='died' and feature='death' and t<=?",(run,i,g,st+620000)).fetchall():
          c=[(t-x)/1000 for x,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='external_cast' and t between ? and ?",(run,g,t-12000,t)) if json.loads(p).get('spell')==6940]
          tot=d.execute('select sum(health_removed),max(max_hp) from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,t-5000,t+50)).fetchone()
          sp=d.execute('select spell,round(100.0*sum(health_removed)/max(max_hp)) from damage_taken where run_id=? and guid=? and t between ? and ? group by 1 order by 2 desc limit 4',(run,g,t-5000,t+50)).fetchall()
          n+=1;w+=bool(c); print(db,k,round((t-st)/1000,1),'sacrifice standing since',c,'lost 5 s %',round(100*(tot[0] or 0)/(tot[1] or 1)),sp)
  print(db,'paladin deaths',n,'with own Sacrifice standing',w)
