# place orders: how long from issue to the end state, by need; missed and replaced ones in detail. usage: ord.py db:run
import sqlite3,sys,json,collections,statistics as st
db,run=sys.argv[1].split(':'); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); O=collections.defaultdict(list)
for t,g,ins,ty,p in c.execute("select t,guid,instance_id,type,payload from event_row where run_id=? and payload like '%\"kind\":\"place\"%' order by t",(int(run),)):
  p=json.loads(p); O[p.get('order_id') or p.get('id'),ins].append((t,p.get('state') or ty,p,g))
R=collections.defaultdict(list); ex=collections.defaultdict(list); 
for k,v in O.items():
  s=[x[1] for x in v]; p=v[0][2]; end=v[-1]; key=(p['need'],s[-1],end[2].get('reason'))
  R[key].append((p['travel'],(end[0]-v[0][0])/1000,'accepted' in s,p.get('late'),p.get('role'))); ex[key].append((v[0][3],v[0][0],p))
for k,v in sorted(R.items(),key=lambda x:-len(x[1])): print(k,len(v),'travel',round(st.median(x[0] for x in v),1),'p90',round(sorted(x[0] for x in v)[int(.9*len(v))],1),'open s',round(st.median(x[1] for x in v),2),'accepted',sum(x[2] for x in v),'late',sum(bool(x[3]) for x in v),dict(collections.Counter(x[4] for x in v)))
print(next(iter(O.values()))[0][2])
for (g,t,p) in ex[('hazard','missed','range')][:5]:
  print('--',p); 
  for r in c.execute("select t-?,type,substr(payload,1,260) from event_row where run_id=? and guid=? and t between ? and ? and feature in('avoid','order','steer') order by t",(t,int(run),g,t-200,t+4000)).fetchmany(9): print('   ',r)
