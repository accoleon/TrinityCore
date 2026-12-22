import re,sys,math,json,sqlite3
db,log=sys.argv[1:3]; c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]
c.row_factory=None
g={n:i for i,n in c.execute("select guid,name from bot")}
# offset server ms -> epoch from encounter instance opened
off={i:o for i,o in c.execute("select instance_id,opened_ms from encounter where run_id=? and name='Nalorakk'",(run,))}
eng={}; M={}; H=[]
for l in open(log):
    m=re.search(r"\[(\d+)\] i(\d+) Nalorakk: engaged by",l)
    if m: eng[m[2]]=int(m[1])
    m=re.search(r"\[(\d+)\] i(\d+) Nalorakk: Echoing Maul mark expires on (\w+) at \(([\d.-]+), ([\d.-]+)\)",l)
    if m: M[m[2],m[3]]=(int(m[1]),float(m[4]),float(m[5]))
    m=re.search(r"\[(\d+)\] i(\d+) Echoing Maul 1242887 by Echo of Nalorakk at \(([\d.-]+), ([\d.-]+)\) hits [1-9]\d*: (.*)",l)
    if m:
        for q in m[5].strip().split(", "): H.append((int(m[1]),m[2],float(m[3]),float(m[4]),q))
for t,i,x,y,q in H:
    k=M.get((i,q))
    if not k or abs(k[0]-t)>300 or int(i) not in off: continue
    T=off[int(i)]+t-eng[i]; d=math.dist((x,y),k[1:])
    e=[(tt-T,json.loads(p)) for tt,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='avoid' and t between ? and ? and payload like '%carried%' order by t",(run,g[q],T-4600,T+100))]
    print(i,q,"cyc %.0f"%((t-eng[i])/1000),"echo yd %.1f"%d,"dropped",k[1:],"|"," ; ".join(f"{a/1000:.1f} {p.get('what')} {p.get('chosen')} safe {p.get('safe')} ({p.get('spot_x',0):.0f},{p.get('spot_y',0):.0f})" for a,p in e if p.get("spot_x"))[-330:])
