# each Cryo Surge application: members struck by its ticks, by the bearer's role and act. usage: cryo2.py label=db:run ...
import sqlite3,sys,json,collections
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}
for a in sys.argv[1:]:
  lab,db=a.split('='); db,run=db.split(':'); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); R=collections.defaultdict(list); ap=collections.Counter(); ex=[]
  for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem={g:SP.get(sp) for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,))}
    ev=[(t,g,f,ty,json.loads(p)) for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and guid is not null and (payload like '%1239860%' or payload like '%\"need\":\"apart\"%') and feature in('dispel','avoid') order by t",(run,ins))]
    hit=c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1239871 and damage+absorbed>0 order by t',(run,ins)).fetchall()
    ap['apart']+=sum(p.get('need')=='apart' for *_,p in ev)
    for t,g,f,ty,p in ev:
      if (f,ty)!=('dispel','applied') or g not in mem: continue
      end=min([u for u,h,ff,tt,q in ev if h==g and (ff,tt)==('dispel','ended') and u>=t] or [t+10000])
      k=[(u,h) for u,h in hit if t+500<=u<=end+60]; tick=collections.defaultdict(set)
      for u,h in k: tick[(u-t+150)//1000].add(h)
      tick={z:v for z,v in tick.items() if g in v}
      car=[q for u,h,ff,tt,q in ev if h==g and q.get('what')=='carried' and t-50<=u<=end]; ce=[q for u,h,ff,tt,q in ev if h==g and q.get('what')=='carried_end' and end-50<=u<=end+300]
      act=car[0]['chosen'] if car else 'stays'
      R[mem[g] if mem[g]=='Blood' else 'other',act].append((len(tick.get(1,())),len(tick),sum(map(len,tick.values())),(end-t)/1000,car[0].get('travel_yd') if car else None,ce[0].get('nearest_member_yd') if ce else None))
      if act=='stays' and mem[g]!='Blood': ex.append((ins,mem[g],round((t-s)/1000),len(tick)))
  print(lab,dict(ap)); n=sum(map(len,R.values())); print('  all',n,'struck a tick',round(sum(x[2] for v in R.values() for x in v)/max(1,sum(x[1] for v in R.values() for x in v)),2),'strikes an aura',round(sum(x[2] for v in R.values() for x in v)/n,2))
  for k,v in sorted(R.items()):
    f=[x[0] for x in v if x[0]]; tr=sorted(x[4] for x in v if x[4] is not None); nr=sorted(x[5] for x in v if x[5] is not None)
    print('  ',k,'auras',len(v),'with a first tick',len(f),'struck by it',round(sum(f)/max(1,len(f)),2),'ticks an aura',round(sum(x[1] for x in v)/len(v),1),'strikes an aura',round(sum(x[2] for x in v)/len(v),2),'walk',tr[len(tr)//2] if tr else None,'nearest at end',nr[len(nr)//2] if nr else None)
  print('   others that stay',ex[:12])
