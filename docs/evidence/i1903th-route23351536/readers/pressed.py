"""pressed.py DB: each death to second 800: the member's own defensive orders in the 90 s before it, and what struck it in the last 6 s (share of its full health)."""
import sqlite3,json,sys
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
for t,k,g,s,st in c.execute("select d.t,k.id,d.guid,m.spec,k.started_ms from damage_taken d join keystone_member m on m.guid=d.guid join keystone_run k on k.id=m.keystone_run where d.killed>0 and d.t between k.started_ms and k.started_ms+800000 order by 2,1").fetchall():
    o=[(round((x-t)/1000,1),j['spell_name'],j['state'],j['reason']) for x,p in c.execute("select t,payload from event_row where guid=? and type='order' and t between ? and ? and payload like '%\"kind\":\"defensive%'",(g,t-90000,t)) for j in (json.loads(p),) if j['state'] in('fired','refused','expired')]
    d=c.execute("select u.name,d.spell,round(sum(d.health_removed*1.0/d.max_hp),2) from damage_taken d left join unit u on u.id=d.source where d.guid=? and d.t between ? and ? group by 1,2 order by 3 desc limit 4",(g,t-6000,t)).fetchall()
    print('key',k,'spec',s,'second',round((t-st)/1000,1),'orders',o,'| last 6 s',d)
