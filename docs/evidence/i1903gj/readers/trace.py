import sqlite3,json,sys
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=int(sys.argv[2]); eid=int(sys.argv[3]); who=sys.argv[4]; a,b=float(sys.argv[5]),float(sys.argv[6]); skip=set((sys.argv[7] if len(sys.argv)>7 else '').split(','))
names=dict(c.execute("select guid,name from bot")); o=c.execute("select opened_ms from encounter where run_id=? and id=?",(R,eid)).fetchone()[0]
g=[g for g,n in names.items() if n==who][0]
last=None
for t,f,ty,p,x,y in c.execute("select t,feature,type,payload,x,y from event where run_id=? and guid=? and t between ? and ? order by t",(R,g,o+a*1000,o+b*1000)):
    if f in skip or f+'.'+ty in skip: continue
    d=json.loads(p); s=json.dumps({k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if v not in('',0,False,None) and k not in('party','group','instance_id','bot','order_id','class','role','spec','by')})
    if (f,ty,s)==last: continue
    last=(f,ty,s); print(f"{(t-o)/1000:.2f} ({x or 0:.1f},{y or 0:.1f}) {f}.{ty} {s[:230]}")
