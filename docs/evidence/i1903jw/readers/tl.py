"""tl.py DB RUN TANK T0 T1 [kinds]: the puller's decision rows, seconds from the wave's start"""
import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); n=sys.argv[3]
g=c.execute('select guid from bot where name=?',(n,)).fetchone()[0]
k=c.execute("select min(t) from event where run_id=? and guid=? and feature='run' and type='keystone_start' or run_id=? and guid=? and feature='run' and type='keystone'",(run,g,run,g)).fetchone()[0]
skip={('damage',),}
drop='metrics heal damage facing rotation spacing avoid consumable trinket steer owner dispel loot repair bags timeline cooldown'.split()
last=None
for t,f,ty,x,y,p in c.execute("select t,feature,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? order by t,id",(run,g,k+int(float(sys.argv[4])*1000),k+int(float(sys.argv[5])*1000))):
    if f in drop or (f,ty) in {('pull','stand_pack'),('pull','stand'),('target','assist'),('controller','order')} : continue
    d=json.loads(p); key=(f,ty,p if f!='carry' else (d.get('result'),d.get('to_x')))
    if key==last: continue
    last=key
    print(f'{(t-k)/1000:7.1f} ({x:.0f},{y:.0f}) {f}.{ty}',' '.join(f'{a}={round(b,1) if isinstance(b,float) else b}' for a,b in d.items() if a not in('group','instance_id'))[:420])
