"""replay.py KEY...: the members' walk of every `Party` stand gather simulated on the recorded tank walk, before and after the change (the trail walked from the newest
point beside the member; a member without a way goes on behind the puller). Yards to the tank, recorded / simulated before / after, and the missing damage of seconds (0-20 s after the
newest first hit, 8+ living, against 22980036) in which the simulated member is beyond its reach before and within it after. Undrawn creatures, ground areas, shelters are not simulated."""
import sys,pickle,math,collections as C,io,contextlib
KS=sys.argv[1:] or "aa ab ac ad".split(); sys.argv=["x",*KS]
with contextlib.redirect_stdout(io.StringIO()): exec(open("readers/split.py").read())
H=math.hypot; SPEED=7.5; DT=.5
def lerp(P,t):
    i=bisect.bisect_left(P,(t,)); 
    if i==0: return P[0][1:]
    if i>=len(P): return P[-1][1:]
    a,b=P[i-1],P[i]; f=(t-a[0])/max(1e-6,b[0]-a[0]); return (a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]))
def frm(tr,last,p,new):
    ds=[H(q[0]-p[0],q[1]-p[1]) for q in tr[:last+1]]
    if new:
        for i in range(last,-1,-1):
            if ds[i]<8: return i
    return min(range(last+1),key=ds.__getitem__)
def sim(g,start,new):
    tr=[]; p=start; out={}; follow=None; followed=False
    t=g["t0"]
    while t<g["t1"]:
        T=lerp(g["tank"],t)
        if not tr or H(T[0]-tr[-1][0],T[1]-tr[-1][1])>=3: tr.append(T)
        S=g["stand"]; w=g["t0xy"]
        for a,x,y in g["waits"]:
            if a<=t: w=(x,y)
        at,ownway="wait_point",False
        for a,x,o in g["mw"]:
            if a<=t: at,ownway=x,o
        back=t>=g["back"]
        F=frm(tr,len(tr)-1,p,new); to=min(range(len(tr)),key=lambda i:H(tr[i][0]-S[0],tr[i][1]-S[1])); leads=to>F and H(tr[to][0]-S[0],tr[to][1]-S[1])<H(p[0]-S[0],p[1]-S[1])
        if new:
            if follow is None or H(T[0]-follow[0],T[1]-follow[1])>24:
                follow=next((q for q in reversed(tr) if H(T[0]-q[0],T[1]-q[1])>=12 and H(q[0]-S[0],q[1]-S[1])>=20),follow)
            fw=not ownway and (followed or (not leads and H(T[0]-w[0],T[1]-w[1])>24)) and at!="stand" and not back and follow
            followed=followed or bool(fw)
            goal=follow if fw else S if at=="stand" or back else p if at=="stays" or (followed and ownway) else w
        else: goal=S if at=="stand" or back and at!="stays" else p if at=="stays" else w
        if t>=g["stand_at"]: goal=T
        left=SPEED*DT
        for _ in range(6):
            dg=H(goal[0]-p[0],goal[1]-p[1])
            if dg<3 or left<=0: break
            last=min(range(len(tr)),key=lambda i:H(tr[i][0]-goal[0],tr[i][1]-goal[1])); own=ownway and goal==S
            k=frm(tr,last,p,new)
            while k<last and H(tr[k][0]-p[0],tr[k][1]-p[1])<8: k+=1
            step=goal if own or dg<H(tr[last][0]-goal[0],tr[last][1]-goal[1]) or (k==last and H(tr[k][0]-p[0],tr[k][1]-p[1])<8) else tr[k]
            ds=H(step[0]-p[0],step[1]-p[1])
            if ds<1e-6: break
            u=min(left,ds); p=(p[0]+(step[0]-p[0])*u/ds,p[1]+(step[1]-p[1])*u/ds); left-=u
        out[int(t)]=H(p[0]-T[0],p[1]-T[1]); t+=DT
    return out
R=rate(REF[:1]); tot=C.Counter(); per=C.defaultdict(C.Counter); err=[]; D=C.defaultdict(list); worse=0
for K in KS:
    d=load(K); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]
    dm=C.defaultdict(C.Counter)
    for r in d["done"]: dm[r[1]][int(r[0])]+=r[5]
    TK=[(q[0],q[1],q[2]) for q in d["pos"]["Blood"]]+[(t,p["tank_x"],p["tank_y"]) for t,m,f,x,y,p in ev if f=="pull.stand_pack"]; TK.sort()
    gs=[]; g=None
    for t,m,f,x,y,p in ev:
        if f!="pull.chain": continue
        r=p["result"]
        if r=="begin": g=dict(t0=t,kind=None,waits=[],mw=C.defaultdict(list),back=1e9,stand_at=1e9); 
        elif g is None: continue
        elif r=="stand_plan": g["kind"]=p["kind"]; g["stand"]=(p["x"],p["y"])
        elif r=="party_approach": g["waits"].append((t,p["x"],p["y"]))
        elif r=="member_wait": g["mw"][m].append((t,p["at"],p["own_way"]))
        elif r=="regroup": g["back"]=t
        elif r=="stand" and g["stand_at"]>1e8:
            g["stand_at"]=t; g["t1"]=t+15
            if g["kind"]=="party": gs.append(g)
    for g in gs:
        g["tank"]=[q for q in TK if g["t0"]-5<=q[0]<=g["t1"]+2]; g["t0xy"]=lerp(g["tank"],g["t0"]); al=[u for u in real if u["start"]<=g["stand_at"]+5 and u["death"]>g["stand_at"]]
        if len(al)<8: continue
        last=max(u["start"] for u in al)
        line=[]
        for m in ("Arms","Subtlety","Elemental","Holy"):
            q=at(d["pos"][m],g["t0"]); gg=dict(g,mw=g["mw"][m]); a,b=sim(gg,(q[1],q[2]),False),sim(gg,(q[1],q[2]),True); rng=40 if m in("Elemental","Holy") else 15
            w=0
            for s in sorted(a):
                pp=at(d["pos"][m],s); T=lerp(g["tank"],s); rec=H(pp[1]-T[0],pp[2]-T[1])
                if abs(pp[0]-s)<2: err.append(abs(rec-a[s])); 
                if -10<=s-g["stand_at"]<8: D["rec"].append(rec); D["old"].append(a[s]); D["new"].append(b[s])
                L=[u["start"] for u in real if u["start"]<=s<u["death"]]
                if len(L)<8: continue
                k=next((j for j,(x,y) in enumerate(B) if x<=s-max(L)<y),None)
                if k is None: continue
                miss=max(0,R[m][k]-dm[m][s])/1e6
                if a[s]>rng>=b[s]: tot["gained s"]+=1; tot["M"]+=miss; per[m]["M"]+=miss; w+=miss
                elif b[s]>rng>=a[s]: tot["lost s"]+=1; tot["M lost"]+=max(0,R[m][k])/1e6; w-=R[m][k]/1e6
            z=int(g["stand_at"]); line.append(f"{m[:4]} "+"/".join(f"{x:.0f}" for x in (a.get(z,0),b.get(z,0)))+f" {w:+.1f}M")
        print(K,f"{g['t0']:.0f}-{g['stand_at']:.0f}",len(al),"living; yd at the stand before/after:",", ".join(line))
n=len(KS); err.sort()
print("simulated-before vs recorded: median error",round(err[len(err)//2]),"yd, 80th pct",round(err[int(len(err)*.8)]))
for k,v in D.items(): v.sort(); print(k,"10 s before to 8 s after the stand: median",round(v[len(v)//2]),"80th",round(v[int(len(v)*.8)]),"yd; over 30 yd",f"{sum(x>30 for x in v)/len(v):.0%}")
print("per key:",{k:round(v/n,1) for k,v in tot.items()},{m:round(c["M"]/n,1) for m,c in per.items()})
