# rows.py DB SUFFIX LO HI [TYPES] : the tank's and members' pull, wipe, death and gate rows of a party, seconds from its key
import sqlite3,sys,json
db,s,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); ty=sys.argv[5].split(',') if len(sys.argv)>5 else None
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True,timeout=60); n={g:x for g,x in c.execute("select guid,name from bot") if x and x[-2:]==s}
q=",".join(map(str,n)); run,t0=c.execute(f"select run_id,max(t) from event where feature='run' and type='keystone' and guid in ({q}) and payload like '%\"running\"%'").fetchone()
last=None
for t,g,f,y,x,yy,p in c.execute(f"select t,guid,feature,type,x,y,payload from event where run_id=? and guid in ({q}) and t between ? and ? and feature in('pull','wipe','death','gate') and type not in('stand_pack','rate','stand_step') order by t",(run,t0+lo*1000,t0+hi*1000)):
    if ty and y not in ty: continue
    d=json.loads(p); k=(y,d.get('result'),d.get('why'),g)
    if k==last: continue
    last=k; print(f"{(t-t0)/1000:6.1f} {n[g][:4]} ({x or 0:.0f},{yy or 0:.0f}) {f}.{y} {p[:300]}")
