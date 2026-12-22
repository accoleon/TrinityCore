import sqlite3,json
c=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/evidence/i1903iw/work/db/iw.sqlite?mode=ro',uri=True)
print(c.execute("select feature,type,count(*) from event where run_id=7 and payload like '%1238687%' group by 1,2 order by 3 desc limit 12").fetchall())
for r in c.execute("select t,feature,type,payload from event where run_id=7 and payload like '%1238687%' and subsystem='Combat' and feature not in ('damage') limit 6"): print(r[0],r[1],r[2],r[3][:500])
