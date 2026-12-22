# omap.py DB LOG RUN [MINECHOES]: each of our Onslaughts, as kmap.py (boss 9.9 yd before Zul'jarra on the line from the tank)
import sys,math,re,sqlite3
db,log,run=sys.argv[1],sys.argv[2],int(sys.argv[3]); mn=int(sys.argv[4]) if len(sys.argv)>4 else 6
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); g={n:i for i,n in c.execute("select guid,name from bot")}
off=dict(c.execute("select instance_id,min(opened_ms) from encounter where run_id=? and name='Nalorakk' group by 1",(run,))); eng={}; E={}; done={}
for l in open(log):
    m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
    if not m: continue
    t,i,s=int(m[1]),m[2],m[3]
    if "Nalorakk: engaged by" in s:
        E[i]=[]; done[i]=i in eng; eng.setdefault(i,t)
    if done.get(i): continue
    q=re.search(r"mark expires on \w+ at \(([\d.-]+), ([\d.-]+)\)",s)
    if q: E[i].append((float(q[1]),float(q[2])))
    q=re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\)",s)
    if q and int(i) in off:
        T0=off[int(i)]+t-eng[i]; r=c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1",(run,g[q[1]],T0+30)).fetchone()
        z=(float(q[2]),float(q[3])); d0=math.dist(r,z) or 1; u=((z[0]-r[0])/d0,(z[1]-r[1])/d0); b=(z[0]-u[0]*9.9,z[1]-u[1]*9.9); br=math.atan2(u[1],u[0])
        k=(t-eng[i])/1000; liv=E[i][-9:] if k>70 else E[i]
        if len(liv)<mn: continue
        L=sorted((round(math.degrees(math.remainder(math.atan2(p[1]-b[1],p[0]-b[0])-br,2*math.pi))),round(math.dist(p,b))) for p in liv)
        cc=(b[0]-4992,b[1]+4850); toc=math.degrees(math.remainder(math.atan2(-cc[1],-cc[0])-br,2*math.pi))
        lane=min((abs(math.dist(p,b)*math.sin(math.radians(a))),a,dd) for p,(a,dd) in zip(liv,[(math.degrees(math.remainder(math.atan2(p[1]-b[1],p[0]-b[0])-br,2*math.pi)),0) for p in liv]) if abs(a)<90) if any(abs(a)<90 for a,_ in L) else (99,0,0)
        print(q[1][6:],"%4d s boss (%.0f,%.0f) %.0f yd, tank bearing %.0f; centre is %.0f off;"%(k,*cc,math.hypot(*cc),math.degrees(br)%360,toc)," ".join("%d@%d"%x for x in L))
