"""melee.py [-v] KEY...: each second a melee damage dealer stands 8-30 yd from the tank with no creature within 8 yd of it after the stand began (8 or more living, 0-20 s after the newest first hit): what holds it there."""
import sys,re; ARGV=list(sys.argv)
V="-v" in sys.argv; KS=[a for a in sys.argv[1:] if a!="-v"]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
V="-v" in ARGV
T=C.Counter(); PM=C.defaultdict(C.Counter); near=C.defaultdict(list)
for K in KS:
    d=load(K); ev=pickle.load(open(W+K+".pkl","rb"))["ev"]; real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; SP={}; ph={}; marks=[]; dead=C.defaultdict(list)
    for e in ev:
        if e[2]=="pull.stand_pack": SP.setdefault(int(e[0]),e[5])
        if e[2]=="pull.chain" and e[5]["result"] in("begin","regroup","stand"): marks.append((e[0],e[5]["result"]))
        if e[2]=="death.died": dead[e[1]].append((e[0],1))
        if e[2]=="death.revived": dead[e[1]].append((e[0],0))
    ME={m:[e for e in ev if e[1]==m] for m in("Arms","Subtlety")}; cur="none"; i=0; st={}
    for s in range(int(d["end"])+1):
        while i<len(marks) and marks[i][0]<=s+.5: cur=marks[i][1]; i+=1
        st[s]=cur
    for s in range(int(d["end"])):
        if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
        L=[u for u in real if u["start"]<=s<u["death"]]
        if len(L)<8 or s-max(u["start"] for u in L)>=20 or st[s]!="stand": continue
        q=SP.get(s) or SP.get(s-1)
        if not q: continue
        un=[tuple(map(float,x.split(":")[1:3])) for x in q["units"].split(";") if x]; tk=(q["tank_x"],q["tank_y"])
        for m in ME:
            dl=[x for x in dead[m] if x[0]<=s]
            if dl and dl[-1][1]: continue
            p=lin(d["pos"][m],s+.5); p1=lin(d["pos"][m],s+1.5); D=min([math.dist(u,p) for u in un] or [99]); ty=math.dist(p,tk); near[m].append(ty)
            if D<=8 or not 8<ty<=30: continue
            R=[e for e in ME[m] if s-1<=e[0]<s+1]; F={e[2] for e in R}; v=math.dist(p,p1); ty1=math.dist(p1,tk)
            own=[e for e in ME[m] if e[2]=="owner.claim" and e[0]<=s+1 and e[0]+max(1,e[5].get("until_ms",0)/1000)>=s]
            asg=[e for e in ME[m] if e[2]=="target.assist" and e[0]<=s+1]; la=asg[-1] if asg else None
            hold=[e for e in ME[m] if e[2]=="target.threat_hold" and e[0]<=s+1]
            w="owner "+own[-1][5]["owner"]+":"+own[-1][5]["caller"] if own else "hold for threat" if hold and hold[-1][5]["what"].startswith("hold") else "follow" if F&{"follow.follow","follow.stop"} else "no target ("+str(la[5].get("reason",""))[:60]+")" if la and la[5]["what"]!="attack" else "has a target"
            sh=[e for e in ME[m] if e[2] in("steer.leg","shelter.arrive","shelter.hold","shelter.target") and s-3<=e[0]<s+1 and (e[2]!="steer.leg" or e[5].get("caller")=="dungeon_shelter" or "shelter" in str(e[5]))]
            rs=str(la[5].get("reason","")) if la else ""; rs=re.sub(r"[0-9]+$","",rs); rs=re.sub(r"'.*","(creature)",rs)[:46]
            if sh: w="in or to a shelter"
            elif w=="has a target":
                kick=F&{"timeline.kick_step_in"}
                w="kick step in" if kick else "target by: "+rs+(", began here < 3 s ago" if s-la[0]<3 else "")
            g=" walks to it" if v>2.5 and ty1<ty else " walks away" if v>2.5 else " stands"
            T[w+","+g]+=1; PM[w+","+g][m]+=1
            if V: print(K,s,m,f"tank {ty:.0f} yd, nearest {D:.0f}, v {v:.1f}, tank moving {q['tank_moving']}, hp units {len(un)}",w+g,"|","; ".join(f"{e[2]}:"+",".join(str(e[5].get(k)) for k in("what","result","why","reason","caller","owner","gate") if e[5].get(k))[:80] for e in R if e[2] not in("damage.taken","damage.white","rotation.cast_verified","metrics.aura","owner.release","facing.melee_side_facing"))[:420])
for w,x in T.most_common(): print(f"{x/len(KS):5.1f} s a key  {w}  {dict(PM[w])}")
for m in near: near[m].sort(); print(m,"median yd to the tank after the stand",round(near[m][len(near[m])//2],1),"75th",round(near[m][len(near[m])*3//4],1))
