# mem.py DB RUN INST SPEC A B maxlen [exclude-regex]: every row of one member
import sys,sqlite3,re
a=sys.argv; d=sqlite3.connect(f'file:{a[1]}?mode=ro',uri=True); kr,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',a[2:4]).fetchone(); g,=d.execute('select guid from keystone_member where keystone_run=? and spec=?',(kr,a[4])).fetchone()
X=re.compile(a[8]) if len(a)>8 else None
for t,f,ty,by,x,y,p in d.execute("select t,feature,type,by,x,y,payload from event_row where run_id=? and guid=? and t between ? and ? order by t,id",(a[2],g,st+float(a[5])*1000,st+float(a[6])*1000)):
    l='%7.1f %s.%s (%.0f,%.0f) %s'%((t-st)/1000,f,ty,x or 0,y or 0,p.replace('"',''))
    if not X or not X.search(l): print(l[:int(a[7])])
