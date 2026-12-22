# nine.py WDIR: each Onslaught with 6+ Echoes: boss place, lane bearing, Echoes in (along,across) from Zul'jarra, free lane bearings around the boss
import sys,math,re,sqlite3
w=sys.argv[1]; c=sqlite3.connect(f"file:{w}/bots-events.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]
g={n:i for i,n in c.execute("select guid,name from bot")}; off=dict(c.execute("select instance_id,min(opened_ms) from encounter where run_id=? and name='Nalorakk' group by 1",(run,))); eng={}; E={}
def seg(p,z,u,lo=-1.5,hi=9.5):
    a=max(lo,min(hi,(p[0]-z[0])*u[0]+(p[1]-z[1])*u[1])); return math.dist(p[:2],(z[0]+u[0]*a,z[1]+u[1]*a))
for l in open(w+"/Server.log"):
    m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
    if not m: continue
    t,i,s=int(m[1]),m[2],m[3]
    if "Nalorakk: engaged by" in s: E[i]=[]; eng.setdefault(i,t)
    q=re.search(r"mark expires on \w+ at \(([\d.-]+), ([\d.-]+)\)",s)
    if q: E[i].append((float(q[1]),float(q[2]),(t-eng[i])/1000))
    q=re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\) from",s)
    if q and int(i) in off:
        k=(t-eng[i])/1000
        if k<70: continue
        T0=off[int(i)]+t-eng[i]; r=c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1",(run,g[q[1]],T0+30)).fetchone()
        z=(float(q[2]),float(q[3])); d0=math.dist(r,z) or 1; u=((z[0]-r[0])/d0,(z[1]-r[1])/d0)
        b=(z[0]-u[0]*9.9,z[1]-u[1]*9.9); liv=E[i][-9:]
        free=[]
        for a in range(0,360,10):
            v=(math.cos(math.radians(a)),math.sin(math.radians(a))); zz=(b[0]+9.9*v[0],b[1]+9.9*v[1])
            free.append(min(seg(p,zz,v,-10) for p in liv))
        best=max(range(36),key=lambda j:free[j]); bear=math.degrees(math.atan2(u[1],u[0]))%360
        print(i,"%.0f s"%k,"boss from centre (%.0f,%.0f)"%(b[0]-4992,b[1]+4850),"lane bearing %.0f"%bear,"clear %.1f"%min(seg(p,z,u) for p in liv),"| best bearing %d clear %.1f"%(best*10,free[best]),"| nearest echo dropped at %.0f"%min((seg(p,z,u),p[2]) for p in liv)[1],"tank",[round(v) for v in r], "zul",z)
