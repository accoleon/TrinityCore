# owalk.py DB LOG RUN: the same of ours
import sys,math,re,sqlite3,collections as C,statistics as S
db,log,run=sys.argv[1],sys.argv[2],int(sys.argv[3]); c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); g={n:i for i,n in c.execute("select guid,name from bot")}
off=dict(c.execute("select instance_id,min(opened_ms) from encounter where run_id=? and name='Nalorakk' group by 1",(run,))); eng={}; done={}; D=C.defaultdict(list); O=C.defaultdict(list); M={}
pos=lambda n,T:c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1",(run,g[n],T)).fetchone()
for l in open(log):
    m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
    if not m: continue
    t,i,s=int(m[1]),m[2],m[3]
    if "Nalorakk: engaged by" in s: done[i]=i in eng; eng.setdefault(i,t)
    if done.get(i,1) or int(i) not in off: continue
    k=(t-eng[i])/1000; T=off[int(i)]+t-eng[i]
    if k>300: continue
    if "Echoing Maul marks" in s:
        for w,x,y in re.findall(r"(\w+) \(([\d.-]+), ([\d.-]+)\) result",s): M[i,w]=(float(x),float(y))
        q=re.search(r"victim (\w+)",s); M[i,"tank"]=pos(q[1],T) if q and q[1] in g else None
    q=re.search(r"mark expires on (\w+) at \(([\d.-]+), ([\d.-]+)\)",s)
    if q: D[i].append((k,(float(q[2]),float(q[3])),M.get((i,q[1])),M.get((i,"tank"))))
    q=re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\)",s)
    if q:
        r=pos(q[1],T+30); z=(float(q[2]),float(q[3])); d0=math.dist(r,z) or 1; u=((z[0]-r[0])/d0,(z[1]-r[1])/d0); O[i].append((k,(z[0]-u[0]*9.9,z[1]-u[1]*9.9),u))
A=C.defaultdict(list)
for i in D:
    for k,p,s,tk in D[i]:
        nx=[o for o in O[i] if o[0]>k][:1]
        if not nx: continue
        o=nx[0]; al=lambda p:(p[0]-o[1][0])*o[2][0]+(p[1]-o[1][1])*o[2][1]; cyc="first" if k<12 else "second" if (k-5)%65>20 else "after Fury"
        if s: A[cyc+" at mark"].append(al(s)); A[cyc+" walk"].append(math.dist(s,p))
        if tk: A[cyc+" tank at mark"].append(al(tk))
        A[cyc+" at drop"].append(al(p)); A[cyc+" drop from boss"].append(math.dist(p,o[1]))
for k in sorted(A): print("%-24s"%k,"n",len(A[k]),"q1/med/q3",*[round(x) for x in S.quantiles(A[k],n=4)],"positive",sum(x>0 for x in A[k]))
