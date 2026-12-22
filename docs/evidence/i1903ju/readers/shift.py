# shift.py DB "LOG:RUN"...: at each of our Onslaughts (first 300 s): the lane as it was, and the widest lane had the tank first led the boss up to D yd to a clear place
import sys,math,re,sqlite3,statistics as S,collections as C
db=sys.argv[1]; c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); g={n:i for i,n in c.execute("select guid,name from bot")}
def seg(p,o,v,lo,hi):
    a=max(lo,min(hi,(p[0]-o[0])*v[0]+(p[1]-o[1])*v[1])); return math.hypot(p[0]-o[0]-v[0]*a,p[1]-o[1]-v[1]*a)
V=[(math.cos(math.radians(a)),math.sin(math.radians(a))) for a in range(0,360,10)]
R=C.defaultdict(list)
for x in sys.argv[2:]:
    log,run=x.split(":"); run=int(run); off=dict(c.execute("select instance_id,min(opened_ms) from encounter where run_id=? and name='Nalorakk' group by 1",(run,))); eng={}; done={}; E={}
    for l in open(log):
        m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
        if not m: continue
        t,i,s=int(m[1]),m[2],m[3]
        if "Nalorakk: engaged by" in s: done[i]=i in eng; eng.setdefault(i,t); E.setdefault(i,[])
        if done.get(i,1) or int(i) not in off: continue
        k=(t-eng[i])/1000; T=off[int(i)]+t-eng[i]
        if k>300: continue
        q=re.search(r"mark expires on \w+ at \(([\d.-]+), ([\d.-]+)\)",s)
        if q: E[i].append((float(q[1]),float(q[2])))
        q=re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\)",s)
        if q:
            r=c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1",(run,g[q[1]],T+30)).fetchone()
            z=(float(q[2]),float(q[3])); d0=math.dist(r,z) or 1; u=((z[0]-r[0])/d0,(z[1]-r[1])/d0); b=(z[0]-u[0]*9.9,z[1]-u[1]*9.9); liv=E[i][-9:] if k>70 else E[i][:]
            n=min(9,len(liv))
            if n<3: continue
            R[n,"as it was"].append(min(seg(p,b,u,4,20) for p in liv))
            for D in (0,5,8,12):
                best=0
                for v in V if D else V[:1]:
                    for rr in ([D] if D<=5 else [D*.5,D]) if D else [0]:
                        o=(b[0]+v[0]*rr,b[1]+v[1]*rr)
                        for w in V:
                            e=(o[0]+w[0]*20,o[1]+w[1]*20)
                            if math.hypot(e[0]-4992,e[1]+4850)>38: continue
                            best=max(best,min(seg(p,o,w,0,20) for p in liv))
                R[n,"led %2d yd"%D].append(best)
for k in sorted(R): v=sorted(R[k]); print(k,"n",len(v),"med %.1f"%S.median(v),"below 4.5:",sum(x<4.5 for x in v),"below 8:",sum(x<8 for x in v))
