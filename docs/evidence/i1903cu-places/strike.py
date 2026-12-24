# escapes from Pulverize 1240280 and how often another mover replaced them. usage: strike.py [--to=S] label=db:run ...
import sqlite3,sys,json,collections
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}; TO=10**6
for a in sys.argv[1:]:
  if a.startswith('--to='): TO=int(a[5:]); continue
  lab,db=a.split('='); db,run=db.split(':'); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
  esc=rep=repE=turn=blk=0; hits=collections.Counter(); kills=0; casts=0; keys=0; T=[0,0]
  for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    e=s+TO*1000; mem={g:SP.get(sp) for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,))}
    H=[(t,g,k) for t,g,k in c.execute('select t,guid,killed from damage_taken where run_id=? and instance_id=? and spell=1240280 and damage+absorbed>0 and t<?',(run,ins,e)) if g in mem]
    ep=collections.defaultdict(list); starts=[]
    for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='avoid' and type='hazard' and t<? order by t",(run,ins,e)):
      p=json.loads(p); w=p['what']
      if g not in mem: continue
      if w=='ground' and p.get('spell_id')==1240280:
        esc+=1; ep[g].append([t,0,0]); starts.append(t); T[1]+=mem[g]=='Blood'
      elif w=='escape_again' and p.get('spell_id')==1240280 and ep[g]: rep+=1; ep[g][-1][1]+=1; T[0]+=mem[g]=='Blood'
      elif w=='spot_blocked' and ep[g] and t-ep[g][-1][0]<4500: blk+=1
    repE+=sum(x[1]>0 for v in ep.values() for x in v)
    st=sorted(starts); casts+=sum(1 for i,t in enumerate(st) if i==0 or t-st[i-1]>3000); keys+=bool(st)
    for t,g,k in H: hits[mem[g]]+=1; kills+=bool(k)
  print(f'{lab}: keys with a cast {keys}, casts escaped from {casts}, escapes {esc} (tank {T[1]}), replaced {repE} of them, {rep} times (tank {T[0]}), spots blocked {blk} | hits {sum(hits.values())} {dict(hits)} kills {kills}')
