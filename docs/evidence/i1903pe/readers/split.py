"""split.py KEY...: ours, 8+ living, 0-20 s after the newest creature's first hit: what each member does in each second and the damage it deals."""
import sys,pickle,json,math,bisect,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; KS=sys.argv[1:] or "aa ab ac ad".split()
sys.argv=["x",T+"work/j","/dev/null",*KS]; exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
B=[(0,3),(3,6),(6,10),(10,15),(15,20)]
tot=C.defaultdict(C.Counter); dam=C.defaultdict(C.Counter); hit=C.defaultdict(C.Counter); reach=C.defaultdict(C.Counter); sec=C.Counter(); near=C.defaultdict(list); why=C.defaultdict(C.Counter); live=C.Counter(); tank=C.defaultdict(list)
for K in KS:
    d=load(K); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; keys={u["key"] for u in real}
    dm=C.defaultdict(C.Counter); tg=C.defaultdict(lambda:C.defaultdict(set)); cs=C.defaultdict(lambda:C.defaultdict(int))
    for t,s,x,en,k,a in d["done"]: dm[s][int(t)]+=a; tg[s][int(t)].add(k)
    for t,s,x in d["casts"]: cs[s][int(t)]+=1
    SP={}; hold=C.defaultdict(dict); h0={}; last=0; cl=C.defaultdict(dict); o0={}; dead=C.defaultdict(set); dd={}
    for t,m,f,x,y,p in ev:
        if f=="pull.stand_pack": SP.setdefault(int(t),p)
        elif f=="target.threat_hold":
            if p["what"].startswith("hold"): h0[m]=(t,p["what"])
            elif m in h0:
                a,w=h0.pop(m)
                for s in range(int(a),int(t)+1): hold[m][s]=w
        elif f=="target.assist" and p["what"]=="drop" and m in h0:
            a,w=h0.pop(m)
            for s in range(int(a),int(t)+1): hold[m][s]=w
        elif f=="owner.claim":
            for s in range(int(t),int(t+max(.5,p.get("until_ms",0)/1000))+1): cl[m][s]=p["owner"]+":"+p["caller"]
        elif f=="death.died": dd[m]=t
        elif f=="death.revived" and m in dd:
            for s in range(int(dd.pop(m)),int(t)+1): dead[m].add(s)
    for m,a in dd.items():
        for s in range(int(a),3000): dead[m].add(s)
    for s in range(int(d["end"])):
        if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
        L=[u for u in real if u["start"]<=s<u["death"]]
        if len(L)<8: continue
        a=s-max(u["start"] for u in L); k=next((j for j,(x,y) in enumerate(B) if x<=a<y),None)
        if k is None: continue
        sec[k]+=1; live[k]+=len(L); q=SP.get(s) or SP.get(s-1); un=[tuple(map(float,x.split(":")[1:3])) for x in q["units"].split(";") if x] if q else []
        if q: tank[k].append((sum(math.hypot(u[0]-q["tank_x"],u[1]-q["tank_y"])<=10 for u in un)/max(1,len(un)),q["stand"],q["tank_moving"]))
        for m in d["members"]:
            p=at(d["pos"][m],s+.5); D=sorted(math.hypot(u[0]-p[1],u[1]-p[2]) for u in un); mel=m not in("Elemental",) and m!="Holy"
            n8=sum(x<=8 for x in D); 
            p0=at(d["pos"][m],s-.3); p1=at(d["pos"][m],s+1.3); v=math.hypot(p0[1]-p1[1],p0[2]-p1[2])/max(.5,p1[0]-p0[0])
            if s in dead[m]: c="dead"
            elif s in hold[m]: c="hold "+hold[m][s][5:]
            elif cs[m][s] and un and mel and not n8: c="cast, none in 8 yd"
            elif cs[m][s]: c="cast"
            elif not un: c="no pack row"
            elif mel and not n8: c="walk, none in 8 yd" if v>2.5 else "stand, none in 8 yd"
            elif not mel and D[0]>40: c="none in 40 yd"
            elif v>2.5: c="no cast, moving in reach"; why[m][cl[m].get(s,"-")]+=1
            else: c="no cast, standing in reach"
            tot[m,c][k]+=1; dam[m,c][k]+=dm[m][s]; hit[m,c][k]+=len(tg[m][s]); reach[m,c][k]+=n8
            if D: near[m,k].append((D[len(D)//2],D[0],n8))
print("seconds",dict(sec),"living",{k:round(live[k]/sec[k],1) for k in sec})
print("tank: share of the pack within 10 yd / rows with stand / tank moving",{k:tuple(round(sum(x[i] for x in v)/len(v),2) for i in range(3)) for k,v in sorted(tank.items())})
for m in "Blood Arms Subtlety Elemental Holy".split():
    print(m,"median creature yd, nearest yd, within 8:"," / ".join(f"{sorted(x[0] for x in near[m,k])[len(near[m,k])//2]:.0f} {sorted(x[1] for x in near[m,k])[len(near[m,k])//2]:.0f} {sum(x[2] for x in near[m,k])/len(near[m,k]):.1f}" for k in range(5)))
    for (a,c) in sorted((x for x in tot if x[0]==m),key=lambda x:-sum(tot[x].values())):
        print(f"    {c:28}"," / ".join(f"{tot[a,c][k]/sec[k]:4.0%} {dam[a,c][k]/max(1,tot[a,c][k])/1e3:5.0f}k {hit[a,c][k]/max(1,tot[a,c][k]):4.1f}h" for k in range(5)))
    print("     moving without cast, owner:",why[m].most_common(6))
# the missing damage: the reference's damage a second of the spec at the same seconds, less ours, by what the member does
REF="22980036 26968381 27681167 27700909 27177711 26976463 27217303 27263458 27596246 26019547 26582959".split()
def rate(ids):
    r=C.defaultdict(C.Counter); n=C.defaultdict(C.Counter)
    for i in ids:
        d=load(i); real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; dm=C.defaultdict(C.Counter)
        for t,s,x,en,k,a in d["done"]: dm[s][int(t)]+=a
        for s in range(int(d["end"])):
            if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
            L=[u for u in real if u["start"]<=s<u["death"]]
            if len(L)<8: continue
            a=s-max(u["start"] for u in L); k=next((j for j,(x,y) in enumerate(B) if x<=a<y),None)
            if k is None: continue
            for m in d["members"]: r[m][k]+=dm[m][s]; n[m][k]+=1
    return {m:[r[m][k]/n[m][k] for k in range(5)] for m in r}
if len(KS)>1:
    for nm,ids in (("22980036",REF[:1]),("runs with the spec, mean",REF)):
        R=rate(ids); G=C.Counter(); S=0
        print(f"\nmissing damage against {nm}, M a key (mean of {len(KS)}), 0-20 s, by what the member does")
        for m in "Blood Arms Subtlety Elemental Holy".split():
            if m not in R: continue
            row=C.Counter()
            for (a,c),v in tot.items():
                if a==m:
                    for k in range(5): row[c]+=(R[m][k]*v[k]-dam[a,c][k])/1e6/len(KS)
            G.update(row); print(f"  {m:10} total {sum(row.values()):5.0f}: "+", ".join(f"{c} {x:.0f}" for c,x in row.most_common()))
        print("  party total",round(sum(G.values())),", ".join(f"{c} {x:.0f}" for c,x in G.most_common()))
