"""Events of one key: ev.py DB:RUN SUFFIX FROM TO [feature,feature] [grep] [len]"""
import sqlite3,sys,re
db,run=sys.argv[1].rsplit(':',1); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
suf,a,b=sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); F=sys.argv[5].split(',') if len(sys.argv)>5 and sys.argv[5]!='-' else None; R=re.compile(sys.argv[6]) if len(sys.argv)>6 else None; N=int(sys.argv[7]) if len(sys.argv)>7 else 420
for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    M={g:n for g,n in c.execute("select guid,name from keystone_member where keystone_run=?",(k,))}
    if any(v.endswith(suf) for v in M.values()): break
else: sys.exit('no key')
for t,g,f,ty,p,x,y in c.execute("select t,guid,feature,type,payload,x,y from event_row where run_id=? and instance_id=? and t between ? and ? order by t",(run,i,s+a*1000,s+b*1000)):
    if F and f not in F and f'{f}.{ty}' not in F: continue
    l=f"{(t-s)/1000:.1f} {M.get(g,str(g))[:7]} {f}.{ty} ({x or 0:.0f},{y or 0:.0f}) {p}"
    if R and not R.search(l): continue
    print(l[:N])
