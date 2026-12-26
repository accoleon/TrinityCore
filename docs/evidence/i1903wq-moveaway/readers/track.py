import sqlite3,sys
db,lab,unit,lo,hi=sys.argv[1],sys.argv[2],int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
k,inst,st=c.execute("select r.id,instance_id,started_ms from keystone_run r join keystone_member m on m.keystone_run=r.id where substr(name,-2)=?",(lab,)).fetchone()
tank,=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
for t,x,y,z in c.execute("select t,x,y,z from member_sample where guid=? and t between ? and ? order by t",(tank,st+lo*1000-1500,st+hi*1000+1500)): print('t',(t-st)/1000,x/100,y/100,z/100)
for t,x,y,z in c.execute("select t,x,y,z from creature_sample where instance_id=? and unit=? and t between ? and ? order by t",(inst,unit,st+lo*1000,st+hi*1000)): print('c',(t-st)/1000,x/100,y/100,z/100)
