"""Seconds behind the tank and yards beside its line while it draws the snow field's first gather. draw.py ref | draw.py SET.."""
import sys,os,math,collections,statistics as st,sqlite3,bisect
os.environ.setdefault("CLAUDE_JOB_DIR","/home/accoleon/.claude-personal/jobs/25936b7b")
def interp(s,t,gap=4):
    i=bisect.bisect_left(s,(t,))
    if i==0 or i==len(s): return None
    a,b=s[i-1],s[i]
    if b[0]-a[0]>gap*2: return None
    f=(t-a[0])/((b[0]-a[0]) or 1); return (a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]))
def quart(v): v=sorted(v); n=len(v); return "/".join(f"{v[min(n-1,int(n*p))]:.0f}" for p in(.25,.5,.75,.9)) if v else "-"
def report(tag,runs):
    # runs: (tank samples, {member:(role,samples)}, hits [(t,member)], t0)
    for lo,hi in((-20,0),(0,10),(10,20),(20,30),(30,40)):
        D,L,O,M,H,HM,TS=[],[],[],0,0,0,[]
        for T,mem,hits,t0 in runs:
            for t in range(int(lo),int(hi)):
                a=interp(T,t0+t); b=interp(T,t0+t+1)
                if not a or not b: continue
                TS.append(math.dist(a,b))
                for k,(r,s) in mem.items():
                    p=interp(s,t0+t); p2=interp(s,t0+t+1)
                    if not p or not p2: continue
                    D.append(math.dist(a,p))
                    c=[(math.dist(x,p),j/2) for j in range(0,60) for x in[interp(T,t0+t-j/2)] if x]
                    if c:
                        m0=min(c)[0]; j=min(j for d,j in c if d<=m0+2); L.append(j); O.append(m0)
                    h=any(m==k and t0+t<=x<t0+t+1 for x,m in hits); mv=math.dist(p,p2)>3
                    M+=mv; H+=h; HM+=h and mv
        n=len(D) or 1
        print(f"{tag} {lo:+d}..{hi:+d}: tank yd/s median {st.median(TS):.1f} | yd to tank (quartiles, p90) {quart(D)} | seconds behind on its line {quart(L)} | yd beside its line {quart(O)} | moving {M/n:.2f} | seconds with a strike {H/n:.2f}, of them moving {HM/max(1,H):.2f}")
if sys.argv[1]=="ref":
    sys.argv=["x","none"]; src=open(os.environ["CLAUDE_JOB_DIR"]+"/tmp/foc2.py").read().split("def show")[0]; exec(src)
    R=[]
    for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
        r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,_=r.master(); pos=r.positions()
        E=list(m.ref_damage_events(r,0,None)); ev=[r.fs(e["timestamp"]) for e in E if ac.get(e.get("targetID"),{}).get("gameID") in(241874,241876,241872,241911) and e.get("sourceID") in p]
        t0=min(ev); role={k:v["spec"].split("-")[1] for k,v in p.items()}; tk=[k for k,v in role.items() if v in("Blood","Brewmaster","Guardian","Protection","Vengeance")][0]
        S=lambda k:sorted({(x[0],x[1],x[2]) for x in (pos.get(f"{k}.0") or pos.get(str(k)) or [])})
        R.append((S(tk),{k:(role[k],S(k)) for k in p if k!=tk},[(r.fs(e["timestamp"]),e["sourceID"]) for e in E if e.get("sourceID") in p and e["type"]=="damage" and abs(r.fs(e["timestamp"])-t0)<60],t0))
    report("logs",R)
else:
    for SS in sys.argv[1:]:
        f=SS if "/" in SS else os.environ["CLAUDE_JOB_DIR"]+f"/tmp/{SS}.sqlite"; c=sqlite3.connect(f"file:{f}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; R=[]
        for kid,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
            mem={g:r for g,r in c.execute("select guid,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g]][0]
            t0=c.execute("select min(begin_ms) from creature_combat join unit u on u.id=unit where run_id=? and instance_id=? and u.entry in(241809,241874,241872) and begin_y<-5540 and begin_x between 4240 and 4480",(run,i)).fetchone()[0]
            if not t0: continue
            P=collections.defaultdict(list)
            for t,g,x,y in c.execute("select t,guid,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and hp>0 and t between ? and ? order by t",(run,i,t0-60000,t0+60000)): P[g].append(((t-t0)/1000,x,y))
            hits=[((t-t0)/1000,g) for g in mem for t, in c.execute("select t from damage_done where run_id=? and guid=? and t between ? and ? and kind<2",(run,g,t0-20000,t0+45000))]
            R.append((P[tk],{g:(mem[g],P[g]) for g in mem if g!=tk},hits,0))
        report(SS.split("/")[-1],R)
