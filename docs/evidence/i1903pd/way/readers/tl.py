"""One key in steps: damage a second, creatures fighting, tank place, stand reasons, deaths. tl.py SET INSTANCE FROM TO STEP"""
import sqlite3,sys,collections
s,i,a,b,st=sys.argv[1],*map(int,sys.argv[2:6]); c=sqlite3.connect(f'/tmp/pd/{s}/ev.sqlite')
t0,run,kid=c.execute('select started_ms,run_id,id from keystone_run where instance_id=? order by id desc',(i,)).fetchone()
tank=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(kid,)).fetchone()[0]
crit={'Timid Treehopper','Snake'}
f=[(x,y or 1e18,n) for x,y,n in c.execute('select begin_ms,end_ms,u.name from creature_combat cc join unit u on u.id=cc.unit where instance_id=?',(i,)) if n not in crit]
for t in range(a,b,st):
    lo,hi=t0+t*1000,t0+(t+st)*1000
    d=c.execute('select sum(amount+coalesce(absorbed,0)) from damage_done where run_id=? and instance_id=? and t between ? and ?',(run,i,lo,hi)).fetchone()[0] or 0
    p=c.execute('select x/100,y/100,hp*100/max_hp from member_sample where guid=? and run_id=? and t>=? order by t limit 1',(tank,run,lo)).fetchone()
    n=collections.Counter(x[2] for x in f if x[0]<hi and x[1]>lo)
    r=collections.Counter()
    for w,ms in c.execute("select json_extract(payload,'$.was'),json_extract(payload,'$.was_ms') from event_row where instance_id=? and type='stand_reason' and t between ? and ?",(i,lo,hi+0)): r[w]+=min(ms,st*1000)/1000
    dead=[f"{k[0]}:{k[1] or 'melee'}:{k[2]}" for k in c.execute('select b.name,d.spell,u.name from damage_taken d join bot b on b.guid=d.guid left join unit u on u.id=d.source where d.killed=1 and d.run_id=? and d.instance_id=? and d.t between ? and ?',(run,i,lo,hi))]
    print(t,f'{d/st/1e6:.1f}M',p,' '.join(f'{k[:16]}x{v}' for k,v in n.items()),'|',' '.join(f'{k}{v:.0f}' for k,v in r.most_common(2)),'DEAD '+' '.join(dead) if dead else '')
