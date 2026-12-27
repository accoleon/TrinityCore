"""ev.py ARCHIVE LETTERS FROM TO NAME,...: every event row of the named members (first four letters) of one party between two key seconds."""
import sqlite3,json,sys
c=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True); L,a,b,who=sys.argv[2],float(sys.argv[3]),float(sys.argv[4]),sys.argv[5].split(',')
k,run,s=c.execute("select k.id,k.run_id,k.started_ms from keystone_run k join keystone_member m on m.keystone_run=k.id where m.name like ? order by k.id desc limit 1",('%'+L,)).fetchone()
g=dict(c.execute("select guid,name from keystone_member where keystone_run=?",(k,)))
for t,f,ty,gg,p in c.execute("select t,feature,type,guid,payload from event_row where run_id=? and t between ? and ? order by t,id",(run,s+a*1000,s+b*1000)):
    if gg in g and g[gg][:4] in who: print(round((t-s)/1000,2),g[gg][:6],f,ty,p[:230])
