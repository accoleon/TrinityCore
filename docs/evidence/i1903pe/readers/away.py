"""away.py KEY...: stretches of 3 s and more with no creature within 8 yd (melee) / 40 yd (Elemental, Holy) of the member in the first 20 s after a newest first hit, 8+ living."""
import sys,pickle,math,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; KS=sys.argv[1:]
sys.argv=["x",T+"work/j","/dev/null",*KS]; exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
for K in KS:
    d=load(K); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; SP={}
    for e in ev:
        if e[2]=="pull.stand_pack": SP.setdefault(int(e[0]),e[5])
    S=[]
    for s in range(int(d["end"])):
        if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
        L=[u for u in real if u["start"]<=s<u["death"]]
        if len(L)>=8 and s-max(u["start"] for u in L)<20: S.append(s)
    for m in ("Arms","Subtlety","Elemental"):
        run=[]
        for s in S+[9e9]:
            q=SP.get(s)
            if q:
                un=[tuple(map(float,x.split(":")[1:3])) for x in q["units"].split(";") if x]; p=at(d["pos"][m],s+.5); D=min([math.hypot(u[0]-p[1],u[1]-p[2]) for u in un] or [99]); tk=math.hypot(p[1]-q["tank_x"],p[2]-q["tank_y"])
                if D>(40 if m=="Elemental" else 8): run.append((s,D,tk,q["tank_moving"],q["stand"])); continue
            if len(run)>=3:
                a,b=run[0][0],run[-1][0]; p0,p1=at(d["pos"][m],a),at(d["pos"][m],b)
                E=C.Counter(); 
                for e in ev:
                    if e[1]==m and a-3<=e[0]<=b:
                        if e[2]=="target.assist": E["assist "+e[5]["what"]+" "+str(e[5].get("reason",""))[:70]]+=1
                        if e[2]=="owner.claim": E["own "+e[5]["owner"]+":"+e[5]["caller"]]+=1
                        if e[2]in("follow.stop","follow.follow","lead.regroup","shelter.target","encounter.soak","way.round","carry.round","controller.order"): E[e[2]+" "+str(e[5].get("why") or e[5].get("reason") or e[5].get("result") or e[5].get("kind"))[:40]]+=1
                print(K,m,f"{a}-{b} nearest {run[0][1]:.0f}->{run[-1][1]:.0f} tank {run[0][2]:.0f}->{run[-1][2]:.0f} moved {math.hypot(p0[1]-p1[1],p0[2]-p1[2]):.0f} tankmoving {sum(r[3] for r in run)}/{len(run)} stand {sum(r[4] for r in run)}",dict(E.most_common(7)))
            run=[]
