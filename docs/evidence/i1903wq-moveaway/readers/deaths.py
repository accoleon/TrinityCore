"""Every death of a member: second, killer, health over the 6 s before, and what of its defensives had not been pressed for its recovery. deaths.py EVENTS.sqlite"""
import sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for k, inst, st in c.execute("select id,instance_id,started_ms from keystone_run").fetchall():
    for g, n, t, e, sp, x, y in c.execute("select d.guid,m.name,d.t,u.name,d.spell,d.x/100.0,d.y/100.0 from damage_taken d join keystone_member m on m.guid=d.guid and m.keystone_run=? left join unit u on u.id=d.source where d.killed=1 and d.instance_id=?", (k, inst)).fetchall():
        print(n, "%.1f s" % ((t-st)/1000), "by", e, sp, "at", round(x), round(y))
        print("   health", *("%.1f:%d%%" % ((a-t)/1000, 100*h/m) for a, h, m in c.execute("select t,hp,max_hp from member_sample where guid=? and t between ? and ? order by t", (g, t-6000, t))))
        for r in c.execute("select t,u.name,spell,kind,health_removed,absorbed,hp from damage_taken d left join unit u on u.id=d.source where guid=? and t between ? and ? order by t", (g, t-6000, t)): print("   %.2f %s %s %s removed %s absorbed %s left %s" % ((r[0]-t)/1000, *r[1:]))
        print("   its own casts in 60 s", *("%s@%.0f" % (s, (a-t)/1000) for a, s in c.execute("select t,json_extract(payload,'$.spell') from event_row where guid=? and type='cast_verified' and t between ? and ? order by t", (g, t-60000, t))))
