# drops.py DB LOG RUN [MAXS]: per drop: how the spot was chosen, and where the Echo lies at the next Onslaughts from the tank's side (0 = under the throw)
import sys,math,re,sqlite3,json,collections as C,statistics as S
db,log,run=sys.argv[1],sys.argv[2],int(sys.argv[3]); mx=float(sys.argv[4]) if len(sys.argv)>4 else 300
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); g={n:i for i,n in c.execute("select guid,name from bot")}
off=dict(c.execute("select instance_id,min(opened_ms) from encounter where run_id=? and name='Nalorakk' group by 1",(run,))); eng={}; done={}; D=C.defaultdict(list); O=C.defaultdict(list); last={}
for l in open(log):
    m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
    if not m: continue
    t,i,s=int(m[1]),m[2],m[3]
    if "Nalorakk: engaged by" in s: done[i]=i in eng; eng.setdefault(i,t)
    if done.get(i,1) or int(i) not in off: continue
    k=(t-eng[i])/1000; T=off[int(i)]+t-eng[i]
    if k>mx: continue
    q=re.search(r"mark expires on (\w+) at \(([\d.-]+), ([\d.-]+)\)",s)
    if q:
        e=[json.loads(p) for p, in c.execute("select payload from event where run_id=? and guid=? and feature='avoid' and t between ? and ? and payload like '%\"carried%' order by t",(run,g[q[1]],T-4200,T+50))]
        e=[p for p in e if p.get("chosen") or p.get("what") in("carried_no_spot",)]
        p=e[-1] if e else {}; D[i].append((k,q[1],(float(q[2]),float(q[3])),p.get("chosen") or p.get("what") or "none",p,len(e)))
    q=re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\)",s)
    if q:
        r=c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1",(run,g[q[1]],T+30)).fetchone()
        z=(float(q[2]),float(q[3])); d0=math.dist(r,z) or 1; u=((z[0]-r[0])/d0,(z[1]-r[1])/d0); O[i].append((k,(z[0]-u[0]*9.9,z[1]-u[1]*9.9),u))
def rel(p,b,u): v=(p[0]-b[0],p[1]-b[1]); return v[0]*u[0]+v[1]*u[1],abs(v[0]*u[1]-v[1]*u[0])
A=C.Counter(); F=C.Counter(); Q=C.Counter()
for i in D:
    for k,who,p,ch,pl,n in D[i]:
        nx=[o for o in O[i] if o[0]>k][:3]
        A[ch]+=1
        if nx:
            f=[rel(p,o[1],o[2]) for o in nx]; F[ch]+=f[0][0]>0; Q[ch]+=any(x>0 and y<8 for x,y in f)
            if "-v" in sys.argv: print(i,who,round(k),ch,n,"spot %.0f yd off"%math.dist(p,(pl.get("spot_x",0),pl.get("spot_y",0))) if pl.get("spot_x") else "","trav",round(pl.get("travel_yd",0)),"rel",[(round(x),round(y)) for x,y in f])
for ch in A: print(ch,"drops",A[ch],"in the tank's half at the next Onslaught",F[ch],"within 8 yd of the lane at one of the next three",Q[ch])
S225=(math.cos(math.radians(225)),math.sin(math.radians(225))); B=C.Counter(); N=C.Counter()
for i in D:
    for k,who,p,ch,pl,n in D[i]:
        nx=[o for o in O[i] if o[0]>k][:1]; pr=[o for o in O[i] if o[0]<k][-1:]
        if not nx: continue
        o=nx[0]; b=(pr or nx)[0][1]; w=rel(p,b,S225)[0]; a=rel(p,o[1],o[2])[0]; off=abs(math.degrees(math.remainder(math.atan2(o[2][1],o[2][0])-math.radians(225),2*math.pi)))
        B[("walk-side front" if w>0 else "walk-side behind"),("tank front" if a>0 else "tank behind"),"tank off walk>40" if off>40 else "tank off walk<=40"]+=1; N[ch,w>0]+=1
for x in sorted(B.items()): print(x)
print(N)
