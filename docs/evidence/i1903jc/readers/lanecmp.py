# At each Onslaught cast start: the living Echo nearest to the 10 yd flight line of the last hit (Zul'jarra's place, away from Nalorakk), stored kills and our pulls;
# and each drop's distance from the line at the next Onslaught, by the number of Echoes standing
import sys,glob,math,re,sqlite3,statistics as S,collections as C
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903jc/tree/docs/evidence/i1903dw/scripts")
def seg(p,z,u):
    a=max(-1.5,min(9.5,(p[0]-z[0])*u[0]+(p[1]-z[1])*u[1])); return math.dist(p,(z[0]+u[0]*a,z[1]+u[1]*a))
def show(n,R):
    for k in sorted(R):
        v=sorted(R[k]); print(n,"Echoes",k,"n",len(v),"nearest to the flight line med %.1f"%S.median(v),"within 3 yd:",sum(x<3 for x in v),"within 4.5:",sum(x<4.5 for x in v))
import os; os.chdir(os.path.dirname(os.path.abspath(__file__)))
from echo import load
R=C.defaultdict(list); Z=[]; BC=[]
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    if d["key"]<14: continue
    n=C.Counter(e["targetID"] for e in d["taken"] if e.get("abilityGameID")==1297797)
    if not n: continue
    tank=n.most_common(1)[0][0]
    for e in ev:
        if e.get("abilityGameID")==1297792 and e["type"] in("cast","begincast") and e.get("x") and e.get("resourceActor")==1:
            t=e["timestamp"]; b=(e["x"]/100,e["y"]/100); a=at(tank,t)
            if not a: continue
            r=math.dist(a,b) or 1; u=((a[0]-b[0])/r,(a[1]-b[1])/r); z=(a[0]+4*u[0],a[1]+4*u[1])
            liv=[v["pos"] for v in echoes.values() if v["pos"] and v["t"]<=t+500 and t+8000<v["end"]+15000]
            if liv: R[len(liv)//3*3].append(min(seg(p,z,u) for p in liv)); Z.append(b); 
show("stored",R)
for w in sys.argv[1:]:
    R=C.defaultdict(list); E=C.defaultdict(list); T={}
    c=sqlite3.connect(f"file:{w}/bots-events.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]
    g={n:i for i,n in c.execute("select guid,name from bot")}; off=dict(c.execute("select instance_id,min(opened_ms) from encounter where run_id=? and name='Nalorakk' group by 1",(run,))); eng={}
    for l in open(w+"/Server.log"):
        m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
        if not m: continue
        t,i,s=int(m[1]),m[2],m[3]
        if "Nalorakk: engaged by" in s: E[i]=[]; eng.setdefault(i,t)
        q=re.search(r"mark expires on \w+ at \(([\d.-]+), ([\d.-]+)\)",s)
        if q: E[i].append((float(q[1]),float(q[2])))
        q=re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\)",s)
        if q and int(i) in off:
            T0=off[int(i)]+t-eng[i]; r=c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1",(run,g[q[1]],T0+30)).fetchone()
            z=(float(q[2]),float(q[3])); d0=math.dist(r,z) or 1; u=((z[0]-r[0])/d0,(z[1]-r[1])/d0)
            k=(t-eng[i])/1000; liv=E[i][-9:] if k>70 else E[i]
            if liv: R[len(liv)//3*3].append(min(seg(p,z,u) for p in liv))
    show(w.split("/")[-1],R)
