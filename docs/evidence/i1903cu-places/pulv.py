# each member struck by Pulverize 1240280: its last 6 s of movement rows. usage: pulv.py db [key]
import sqlite3,sys,json,math
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); only=int(sys.argv[2]) if len(sys.argv)>2 else 0
for run,kid,ins,s in c.execute('select run_id,id,instance_id,started_ms from keystone_run').fetchall():
  if only and ins!=only: continue
  mem={g:SP.get(sp) for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,))}
  for t,g,x,y,d,m,k in c.execute('select t,guid,x,y,damage+absorbed,max_hp,killed from damage_taken where run_id=? and instance_id=? and spell=1240280 and damage+absorbed>0 order by t',(run,ins)).fetchall():
    if g not in mem: continue
    print(f'## key {ins} {round((t-s)/1000)}s {mem[g]} {100*d/max(1,m):.0f}% killed {k} at {x/100:.0f} {y/100:.0f}')
    for u,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and feature in('avoid','steer','pull','follow','carry','controller','prison','way','owner') order by t",(run,g,t-6000,t+200)):
      q=json.loads(p)
      if f=='controller' and q.get('kind') not in('place','position','pull_walk','shelter','position','pull_chain','floor','soak','target'): continue
      print(f'   -{(t-u)/1000:.2f}',f,ty,{z:(round(v,1) if isinstance(v,float) else v) for z,v in q.items() if z in('what','kind','need','state','reason','why','caller','claim','owner','by','chosen','own_why','spell_id','spot_x','spot_y','path_yd','dst_x','dst_y','late','spell','left_ms','cast_left_ms','budget_yd','hazard_yd','end_x','end_y','lane','claimant','target')})
