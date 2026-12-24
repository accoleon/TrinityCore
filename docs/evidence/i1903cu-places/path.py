# walks out of Rotten Ground by role: length, time in the episode, walks back. usage: path.py label=db:run ...
import sqlite3,sys,json,collections,statistics as st
q=lambda v,p: round(sorted(v)[int(p*(len(v)-1))],1) if v else None
for a in sys.argv[1:]:
  lab,db=a.split('='); db,run=db.split(':'); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); L=collections.defaultdict(list); D=collections.defaultdict(list); open_={}
  role=dict(c.execute('select guid,role from keystone_member where keystone_run in (select id from keystone_run where run_id=?)',(run,)))
  ks=dict(c.execute('select instance_id,started_ms from keystone_run where run_id=?',(run,))); hits=collections.Counter()
  for t,g,ins,p in c.execute("select t,guid,instance_id,payload from event_row where run_id=? and feature='avoid' and type='hazard' order by t",(run,)):
    if g not in role or t-ks.get(ins,0)>300000: continue
    p=json.loads(p); w=p['what']
    if w=='ground' and p.get('spell')=='Rotten Ground': L[role[g]].append(p.get('path_yd',-1)); open_.setdefault(g,t)
    if w=='clear' and g in open_: D[role[g]].append((t-open_.pop(g))/1000)
  for ins,g,n in c.execute("select instance_id,guid,count(*) from damage_taken d where run_id=? and spell in (1297701,1297700,1297702) group by 1,2",(run,)):
    if g in role: hits[role[g]]+=n
  print(lab,{r:(len(v),q(v,.5),q(v,.9),'s',q(D[r],.5),q(D[r],.9)) for r,v in L.items()},'hits',dict(hits))
