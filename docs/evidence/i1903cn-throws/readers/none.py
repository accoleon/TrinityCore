import sqlite3,json
q=sqlite3.connect("file:/tmp/i1903cn/w1.sqlite?mode=ro",uri=True)
for t,g,i,p in q.execute("select t,guid,instance_id,payload from event_row where type='throw_answer' order by t").fetchall():
    p=json.loads(p); n=q.execute("select substr(name,1,4) from keystone_member where guid=?",(g,)).fetchone()[0]
    r=q.execute("select t,payload from event_row where guid=? and type='defensive_hit' and t<=? order by t desc limit 1",(g,t)).fetchone()
    own=(json.loads(r[1]).get('ready')or{}).get('own') if r else None
    last={s:round((t-x)/1000) for s in(108271,498,403876,642,633,31224,1966,118038,198103,1295247) for (x,) in [q.execute("select max(t) from member_aura where guid=? and spell=? and what=0 and t<=?",(g,s,t)).fetchone()] if x}
    pt=[round((t-x)/1000) for x,y in q.execute("select t,payload from event_row where guid=? and feature='consumable' and type='used' and t<?",(g,t)) if 'heal_potion' in y]
    print(i,n,p['what'],'fly' if p['thrown'] else 'before',f"hit {p['hit_pct']:.0f}-{p['absorb_pct']:.0f} hp {p['hp_pct']:.0f} cast {p['cast_left_ms']}", 'snap age',r and (t-r[0]),'own[spell,ready_in,stands]',own,'last',last,'potion',pt)
