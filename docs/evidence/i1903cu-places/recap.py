# each death chain: the hits of the dead member's last 8 s, its place, the healer's distance and state, the place orders of both. usage: recap.py db:run
import sqlite3,sys,json,math,collections
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}
db,run=sys.argv[1].split(':'); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); un=dict(c.execute('select id,name from unit'))
for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
  mem={g:SP.get(sp) for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,))}; hl=[g for g in mem if mem[g]=='Holy'][0]; tk=[g for g in mem if mem[g]=='Blood'][0]
  def at(g,t):
    r=c.execute('select x,y,hp,max_hp from member_sample where run_id=? and instance_id=? and guid=? and t between ? and ? order by t desc limit 1',(run,ins,g,t-2500,t)).fetchone(); return r and (r[0]/100,r[1]/100,r[2]/max(1,r[3]))
  last=0
  for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 order by t',(run,ins)).fetchall():
    if g not in mem or t>s+560000: continue
    start=t-last>15000; last=t
    b=c.execute("select min(begin_ms) from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and entry=241812",(run,ins)).fetchone()[0]
    p=at(g,t-300); h=at(hl,t-300); k=at(tk,t-300); d=lambda a,b: round(math.hypot(a[0]-b[0],a[1]-b[1])) if a and b else None
    hits=c.execute('select ?-t,spell,source,damage,absorbed,hp,max_hp from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ? order by t',(t,run,ins,g,t-8000,t)).fetchall()
    H=' '.join(f'-{a/1000:.1f}s {un.get(sr,"?")[:14]}/{sp} {100*x/max(1,m):.0f}%' for a,sp,sr,x,ab,hp,m in hits if x/max(1,m)>.06)
    O=[]
    for who in {g,hl}:
      for tt,py in c.execute("select t,payload from event_row where run_id=? and instance_id=? and guid=? and t between ? and ? and feature='avoid' and type='hazard' order by t",(run,ins,who,t-8000,t)):
        q=json.loads(py)
        if q['what'] in('ground','front_arc','place','cancel_cast'): O.append(f"{mem[who]} -{(t-tt)/1000:.1f}s {q['what']} {q.get('need') or q.get('spell')} {q.get('chosen','')} {round(q.get('path_yd') or 0)}yd")
    heal=c.execute('select sum(effective+absorbed) from heal_done where run_id=? and guid=? and t between ? and ?',(run,hl,t-8000,t)).fetchone()[0] or 0
    cast=c.execute('select count(*) from heal_done where run_id=? and guid=? and target_guid=? and t between ? and ?',(run,hl,g,t-8000,t)).fetchone()[0] if 'target_guid' in [r[1] for r in c.execute('pragma table_info(heal_done)')] else '?'
    print(('** ' if start else '   ')+f'key {ins} {round((t-s)/1000)}s boss {"+"+str(round((t-b)/1000)) if b and t>b else "before"} {mem[g]} healer {d(p,h)}yd hp {h and round(h[2],2)} tank {d(p,k)}yd hp {k and round(k[2],2)} heal8s {heal/1e6:.1f}M on it {cast} | {H}\n        {"; ".join(O)}')
