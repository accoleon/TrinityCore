"""shroud.py ARCHIVE...: every fatal hit Purgatory took (a hit that removed health, left none and did not kill, the member still alive): what the Shroud asked, heals it took, Death Strikes in its 3 s, and whether it ended in death."""
import sys, sqlite3, json
tot=dead=0
for a in sys.argv[1:]:
    c=sqlite3.connect(f'file:{a}?mode=ro',uri=True); nm=dict(c.execute("select id,name from unit"))
    for g,name,st,run in c.execute("select m.guid,m.name,k.started_ms,k.run_id from keystone_member m join keystone_run k on k.id=m.keystone_run where m.spec=250").fetchall():
        last=0
        dl=[t for t,in c.execute("select t from event_row where guid=? and feature='death' and type='died'",(g,))]
        for t,src,sp,hr,ab,mx,killed in c.execute("select t,source,spell,health_removed,absorbed,max_hp,killed from damage_taken where guid=? and killed=1 and health_removed>0 order by t",(g,)).fetchall():
            if t-last<=3100: continue
            last=t
            pre=c.execute("select hp from member_sample where guid=? and t<? order by t desc limit 1",(g,t)).fetchone()
            post=c.execute("select hp from member_sample where guid=? and t>? order by t limit 1",(g,t)).fetchone()
            add=c.execute("select count(*),sum(health_removed) from damage_taken where guid=? and killed=1 and t>? and t<=?",(g,t,t+3000)).fetchone()
            hab=c.execute("select sum(h.absorbed) from heal_done h join unit u on u.id=h.target where u.name=? and h.t between ? and ?",(name,t,t+3050)).fetchone()[0]
            ds=[round((x-t)/1000,1) for x,p in c.execute("select t,payload from event_row where guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(g,t,t+3300)) if json.loads(p).get('spell')==49998]
            d=[x for x in dl if t<=x<=t+3400]; tot+=1; dead+=bool(d)
            print(a[2:4],name,f"{(t-st)/1000:.1f}",nm.get(src),sp or 'melee',f"removed {hr/1e3:.0f}K of max {mx/1e3:.0f}K | health sampled before {pre and pre[0]//1000} after {post and post[0]//1000} | further fatal {add[0]} {(add[1] or 0)//1000}K | heals absorbed {(hab or 0)/1e3:.0f}K | Death Strike at {ds} |",'DIES' if d else 'lives')
print('fatal hits taken',tot,'ended in death',dead)
