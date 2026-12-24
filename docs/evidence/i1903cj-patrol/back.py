import sqlite3,json,math,sys
for f in('lq17','lq15'):
  db=sqlite3.connect(f+'/ev.sqlite')
  for inst,s in db.execute("select instance_id,started_ms from keystone_run order by 1").fetchall():
    tank=db.execute("select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.instance_id=? and m.role='tank'",(inst,)).fetchone()[0]
    ev=[(t,json.loads(p),ty) for t,ty,p in db.execute("select t,type,payload from event_row where instance_id=? and feature='pull' and type in('chain','pull','engaged') and guid=? order by t",(inst,tank))]
    for t,d,ty in ev:
      if ty=='chain' and d['result']=='regroup' and (t-s)/1000<420:
        first=[e for e in ev if e[2]=='chain' and e[1]['result']=='draw' and e[1].get('chain')==d['chain'] and e[0]<=t]
        lastd=first[-1][0] if first else t; fd=first[0][0] if first else t
        S=[(a,x/100,y/100) for a,x,y in db.execute("select t,x,y from member_sample where guid=? and t between ? and ? order by t",(tank,t,t+25000))]
        end=next((a for a,x,y in S if math.dist((x,y),(d['wait_x'],d['wait_y']))<8),None)
        yd=lambda e:sum(math.dist(p[1:],q[1:]) for p,q in zip(S,S[1:]) if q[0]<=e)
        T=min(end or t+25000,t+25000)
        e=yd(T)
        print(f,inst,'t%.0f'%((t-s)/1000),d['chain'],'firstdraw->regroup %.1f lastdraw %.1f'%((t-fd)/1000,(t-lastd)/1000),'wait_yd %.0f'%d['wait_yd'],'walked %.0f in %.1f = %.1f'%(e,(T-t)/1000,e/max(.1,(T-t)/1000)),'arrived' if end else '', '5s %.1f'%(yd(t+5000)/5))
