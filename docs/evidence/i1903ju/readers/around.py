# around.py DB RUN NAME FROM TO [FEATURES]: a member's events in a window of its party's first Nalorakk pull
import sys,sqlite3,json
db,run,name,a,b=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5]); F=sys.argv[6].split(",") if len(sys.argv)>6 else None
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); g=c.execute("select guid from bot where name=?",(name,)).fetchone()[0]
o=c.execute("select min(opened_ms) from encounter e join encounter_player p on p.encounter=e.id where run_id=? and p.guid=? and e.name='Nalorakk'",(run,g)).fetchone()[0]
for t,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t",(run,g,o+a*1000,o+b*1000)):
    if F and f not in F: continue
    j=json.loads(p); print("%6.2f %s %s %s"%((t-o)/1000,f,ty," ".join(f"{k}={v}" for k,v in j.items() if not str(k).endswith("guid"))[:210]))
