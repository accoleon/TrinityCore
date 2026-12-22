"""trace.py DIR SUFFIX ROLE FROM TO [FEATURES]: a member's events between two seconds of its party's first pull, with its place, its distance to the three nearest Echoes and to Nalorakk's last cast place."""
import sys,os,re,json,sqlite3,math
w,suf,ro,a,b=sys.argv[1:6]; a,b=float(a),float(b); feat=sys.argv[6].split(",") if len(sys.argv)>6 else None
c=sqlite3.connect(f"file:{w}/bots-events.sqlite?mode=ro",uri=True); run=int(open(w+"/run.txt").read()) if os.path.exists(w+"/run.txt") else c.execute("select max(run_id) from encounter").fetchone()[0]
S={"Brew":268,"Resto":264,"Feral":103,"Arms":71,"Outlaw":260}[ro]
e,o,i,g,n=c.execute("select e.id,opened_ms,instance_id,p.guid,p.name from encounter e join encounter_player p on p.encounter=e.id where run_id=? and e.name='Nalorakk' and p.name like ? and spec=? and ended_ms>opened_ms+3000 order by opened_ms",(run,"%"+suf,S)).fetchone()
eng=None; E={}; log=[]
for l in open(w+"/Server.log",errors="replace"):
    m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
    if not m or int(m[2])!=i: continue
    t,s=int(m[1]),m[3]
    if "engaged by" in s and eng is None: eng=t
    if eng is None: continue
    k=(t-eng)/1000
    q=re.search(r"mark expires on (\w+) at \(([\d.-]+), ([\d.-]+)\).*Echo of Nalorakk (\S+)$",s)
    if q: E[q[4]]=[k,1e9,float(q[2]),float(q[3])]
    q=re.search(r"Echo of Nalorakk (\S+) vanishes",s)
    if q and q[1] in E: E[q[1]][1]=k
    if a<=k<=b and ("Slash" in s or "cycle step" in s or "leaps" in s or (n in s and "marks" not in s)): log.append((k,"LOG",s[:230]))
for t,f,ty,x,y,p in c.execute("select t,feature,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? order by t,id",(run,g,o+a*1000,o+b*1000)):
    if feat and f not in feat: continue
    if not feat and f in("metrics","heal","rotation"): continue
    k=(t-o)/1000; near=""
    if x is not None: near=" ".join(f"{q[-3:]}@{math.dist((x,y),v[2:]):.1f}" for q,v in sorted(((q,v) for q,v in E.items() if v[0]<=k<=v[1]),key=lambda z:math.dist((x,y),z[1][2:]))[:3])
    log.append((k,f"{f}.{ty} ({x or 0:.1f},{y or 0:.1f}) [{near}]",p[:int(os.environ.get('W','420'))]))
for r in sorted(log,key=lambda r:r[0]): print("%.2f %s %s"%r)
