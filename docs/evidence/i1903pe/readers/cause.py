"""cause.py KEY...: the missing damage of 8+ living, 0-20 s after the newest first hit, against 22980036 (and the spec's mean over the stored runs), by cause; exclusive classes in the order below."""
import sys,pickle,math,collections as C,io,contextlib
KS=sys.argv[1:] or "aa ab ac ad".split(); sys.argv=["x",*KS]
with contextlib.redirect_stdout(io.StringIO()): exec(open("readers/split.py").read())
def causes(K):
    d=load(K); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; ph={}; cur=None; at_={}; kind=None; A=C.defaultdict(dict); SP={}; er=C.defaultdict(set)
    marks=[]
    for t,m,f,x,y,p in ev:
        if f=="pull.chain":
            r=p["result"]
            if r=="begin": marks.append((t,"draw")); at_={}
            elif r=="stand_plan": marks.append((t,"draw "+p["kind"]))
            elif r=="regroup": marks.append((t,"back"))
            elif r in("stand",): marks.append((t,"stand"))
            elif r in("complete","ended","gathered","collapsed","end","timeout","stop") and False: pass
            if r=="member_wait": marks.append((t,"M",m,p["at"],p["own_way"]))
        if f=="pull.stand_pack": SP.setdefault(int(t),p)
        if f=="owner.claim" and p["owner"] in("boon","kick","hazard","gate"): 
            for s in range(int(t),int(t+max(1.5,p.get("until_ms",0)/1000))+1): er[m].add((s,p["owner"]))
    st={}; i=0; phase="none"; mw={}
    for s in range(0,int(d["end"])+30):
        while i<len(marks) and marks[i][0]<=s+.5:
            q=marks[i]; i+=1
            if q[1]=="M": mw[q[2]]=(q[3],q[4])
            else:
                if q[1]=="draw": mw={}
                phase=q[1]
        st[s]=(phase,dict(mw))
    return st,SP,er
G={}
for nm,ids in (("22980036",REF[:1]),("mean of the runs with the spec",REF)):
    R=rate(ids); T=C.Counter(); per=C.defaultdict(C.Counter); secs=C.Counter()
    for K in KS:
        d=load(K); st,SP,er=causes(K); real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; dm=C.defaultdict(C.Counter); cs=C.defaultdict(C.Counter); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]
        hold=C.defaultdict(set); h0={}
        for t,m,f,x,y,p in ev:
            if f=="target.threat_hold":
                if p["what"].startswith("hold"): h0[m]=t
                elif m in h0:
                    for s in range(int(h0.pop(m)),int(t)+1): hold[m].add(s)
            elif f=="target.assist" and p["what"]=="drop" and m in h0:
                for s in range(int(h0.pop(m)),int(t)+1): hold[m].add(s)
        for r in d["done"]: dm[r[1]][int(r[0])]+=r[5]
        for t,m,x in d["casts"]: cs[m][int(t)]+=1
        for s in range(int(d["end"])):
            if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
            L=[u for u in real if u["start"]<=s<u["death"]]
            if len(L)<8: continue
            a=s-max(u["start"] for u in L); k=next((j for j,(x,y) in enumerate(B) if x<=a<y),None)
            if k is None: continue
            q=SP.get(s) or SP.get(s-1); un=[tuple(map(float,x.split(":")[1:3])) for x in q["units"].split(";") if x] if q else []
            tk=at(d["pos"]["Blood"],s+.5)
            for m in d["members"]:
                if m not in R: continue
                p=at(d["pos"][m],s+.5); D=sorted(math.hypot(u[0]-p[1],u[1]-p[2]) for u in un); ty=math.hypot(p[1]-tk[1],p[2]-tk[2]); rng=40 if m in("Elemental","Holy") else 8
                ph,mw=st[s]; w=mw.get(m,("?",0))
                if s in hold[m]: c="held for threat"
                elif m!="Blood" and ty>150: c="over 150 yd behind"
                elif not un: c="no pack row"
                elif m=="Blood": c="tank: "+("strikes" if cs[m][s] else "no cast")
                elif D[0]>rng and ph.startswith("draw") : c=f"away, {ph}, member {w[0]}"
                elif D[0]>rng and ph=="back": c="away, tank walks back, member "+w[0]
                elif D[0]>rng and (s,"kick") in er[m]: c="away, to a caster"
                elif D[0]>rng and ty>30: c="away over 30 yd from the tank after the stand"
                elif D[0]>rng: c="away 8-30 yd from the tank after the stand"
                elif cs[m][s]: c="strikes, "+("draw" if ph!="stand" else "stand")
                elif (s,"hazard") in er[m]: c="walks out of ground"
                else: c="in reach, no cast"
                x=(R[m][k]-dm[m][s])/1e6/len(KS); T[c]+=x; per[c][m]+=x; secs[c]+=1/len(KS)
    print(f"\nagainst {nm}: {sum(T.values()):.0f} M a key"); 
    for c,x in T.most_common(): print(f"  {x:6.0f} M {secs[c]:5.0f} member-s  {c}: "+", ".join(f"{m} {v:.0f}" for m,v in per[c].most_common()))
