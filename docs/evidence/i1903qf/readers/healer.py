"""healer.py DB INSTANCE FROM TO SPEC [REGEX]: what the member of that specialization did: heals (effective), its samples and its rows"""
import sqlite3,sys,re
f,i,a,b,sp=sys.argv[1],*map(float,sys.argv[2:6]); rx=sys.argv[6] if len(sys.argv)>6 else '.'
c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
s=c.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(R,i)).fetchone()[0]
g=c.execute('select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=? and spec=?',(R,i,sp)).fetchone()[0]
u=dict(c.execute('select id,name from unit')); w=(R,g,s+a*1000,s+b*1000); o=[]
for t,x,h,p,am in c.execute('select t,spell,effective,target,amount from heal_done where run_id=? and guid=? and t between ? and ?',w): o.append((t,f'heal {x} -> {u.get(p)} {h} of {am}'))
for t,x,h,mx in c.execute('select t,spell,health_removed,max_hp from damage_taken where run_id=? and guid=? and t between ? and ?',w): o.append((t,f'HIT {x} -{100*h/mx:.0f}'))
for t,x,y,hp,mx,fl,q,tg in c.execute('select t,x/100,y/100,hp,max_hp,flags,spell,target from member_sample where run_id=? and guid=? and t between ? and ?',w): o.append((t,f'at {x},{y} hp {100*hp/(mx or 1):.0f} flags {fl} casting {q}'))
for t,x,wh,d,cs in c.execute('select t,spell,what,duration_ms,caster from member_aura where run_id=? and guid=? and t between ? and ?',w): o.append((t,f'aura {x} what {wh} {d}'))
for t,ft,ty,p in c.execute('select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ?',w): o.append((t,f'{ft}.{ty} {p[:260]}'))
for t,x in sorted(o):
    if re.search(rx,x): print(f'{(t-s)/1e3:.2f} {x}')
