import sqlite3,json,sys
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/ro.sqlite?mode=ro",uri=True)
names=dict(db.execute("select guid,name from bot"))
k=sys.argv[1]; t0=int(sys.argv[2]); a,b=float(sys.argv[3])*1000,float(sys.argv[4])*1000; kinds=sys.argv[5].split(','); w=int(sys.argv[6])
for t,g,s,f,ty,p in db.execute("select t,guid,subsystem,feature,type,payload from event where run_id=2 and t between ? and ? order by t",(t0+a,t0+b)):
    n=names.get(g,'?')
    if not (n.endswith(k) or k in p): continue
    if not any(x==ty or x==f+'.'+ty for x in kinds): continue
    j=json.loads(p)
    for d in ('instance','instance_id','party','order_id','member_guid','caster_guid','target_guid','cast_id','bot_guid'): j.pop(d,None)
    print(f"{(t-t0)/1000:7.2f} {n[:6]} {ty} "+json.dumps(j,separators=(',',':')).replace('"','')[:w])
