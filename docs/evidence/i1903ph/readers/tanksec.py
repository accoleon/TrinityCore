"""tanksec.py [-v] RUN...: each second of the draw of 8 or more creatures (first to last first hit): the tank's speed class, and for a second under 6 yd/s the code path that explains it (ours) or the casts in it (retail)."""
import sys,math,pickle,json,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; W="/home/accoleon/wowmidnight-runtime/evidence/i1903pe/work/"
V="-v" in sys.argv; KS=[a for a in sys.argv[1:] if a!="-v"]
sys.argv=["x",T+"work/j","/dev/null",*KS]; exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
def lin(v,t):
    i=bisect.bisect_left(v,[t])
    if i<=0: return v[0][1:3]
    if i>=len(v): return v[-1][1:3]
    a,b=v[i-1],v[i]; f=(t-a[0])/max(1e-6,b[0]-a[0]); return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f
tot=C.defaultdict(C.Counter); caus=C.defaultdict(C.Counter); n=C.Counter(); casts=C.defaultdict(C.Counter); yds=C.defaultdict(lambda:[0,0]); mv=C.defaultdict(C.Counter)
for K in KS:
    d=load(K); tk=d["pos"][d["tank"]]; side="ours" if len(K)==2 else "ref"
    ev=[e for e in pickle.load(open(W+K+".pkl","rb"))["ev"] if e[1]==d["tank"]] if side=="ours" else []
    sec=[]; o=None
    for e in ev:
        if e[2]=="pull.secure":
            if e[5]["result"]=="begin": o=e[0]
            elif o: sec.append((o,e[0])); o=None
    n[side]+=1
    for us in gathers(d):
        a,b=us[0]["start"],us[-1]["start"]
        if len(us)<8 or any(x[0]<=a<=(x[1] or 0) for x in d["boss"].values()): continue
        xs=[]
        for u in us:
            if u["pos"] and (not xs or math.hypot(u["pos"][0]-xs[-1][0],u["pos"][1]-xs[-1][1])>8): xs.append(u["pos"])
        y=0
        for s in range(int(a),int(b)):
            p,q=lin(tk,s),lin(tk,s+1); v=math.hypot(p[0]-q[0],p[1]-q[1]); y+=v
            c="stand" if v<2 else "slow" if v<6 else "run" if v<8.5 else "fast"; tot[side][c]+=1
            cs=[(t,x) for t,m,x in d["casts"] if m==d["tank"] and s-.2<=t<s+1]
            for t,x in cs: casts[side][("moving " if v>=5 else "slow ")+d["abil"].get(str(x),str(x))]+=1
            if c in("stand","slow"):
                w="?"
                if side=="ours":
                    R=[e for e in ev if s-1.2<=e[0]<s+1]; has=lambda f,k=None,vs=():any(e[2]==f and (k is None or str(e[5].get(k)).startswith(vs)) for e in R)
                    if any(x<s+1 and z>s for x,z in sec): w="secure"
                    elif has("pull.chain","result",("jail",)): w="jail"
                    elif has("pull.chain","result",("draw",)): w="ranged draw"
                    elif has("pull.stand"): w="stand step"
                    elif has("pull.patrol_wait") or has("pull.patrol") : w="patrol"
                    elif has("owner.claim"): w="claim "+[e for e in R if e[2]=="owner.claim"][-1][5]["owner"]
                    elif has("pull.chain","result",("target",)): w="new order"
                    elif has("pull.approach"): w="replan"
                    elif has("pull.chain","result",("stand","collapse","regroup","stop")): w="at the stand/turns back"
                    else:
                        L=[e for e in ev if e[0]<=s and e[2]=="pull.chain"]; w="after "+(L[-1][5]["result"] if L else "-")
                caus[side][c+": "+w]+=1
            if V:
                R=[e for e in ev if s<=e[0]<s+1 and e[2] not in("damage.taken","damage.white","damage.pet_white","rotation.cast_verified","spacing.out_of_melee","metrics.aura","target.assist","pull.stand_pack","owner.release")]
                print(K,s,f"{v:4.1f}",c,(w if c in("stand","slow") else ""),"|",",".join(d["abil"].get(str(x),str(x)) for t,x in cs),"|","; ".join(f"{e[2]}:{e[5].get('result','')}{e[5].get('gate','')}{e[5].get('caller','')}{e[5].get('why','')}" for e in R)[:230])
        yds[side][0]+=y; yds[side][1]+=sum(math.hypot(p[0]-q[0],p[1]-q[1]) for p,q in zip(xs,xs[1:]))
for k in tot:
    S=sum(tot[k].values()); print(f"== {k}: {n[k]} keys, seconds a key {S/n[k]:.0f}: "+", ".join(f"{c} {tot[k][c]/n[k]:.1f} s ({tot[k][c]/S:.0%})" for c in("fast","run","slow","stand")),f"; walked {yds[k][0]/n[k]:.0f} yd, creature to creature {yds[k][1]/n[k]:.0f} yd")
    if k=="ours":
        for w,x in caus[k].most_common(): print(f"   {x/n[k]:5.1f} s a key  {w}")
    print("   casts a key, while moving at 5 yd/s or more / slower"); names={x.split(" ",1)[1] for x in casts[k]}
    for w in sorted(names,key=lambda w:-casts[k]["moving "+w]-casts[k]["slow "+w])[:30]: print(f"      {w:26} {casts[k]['moving '+w]/n[k]:5.1f} / {casts[k]['slow '+w]/n[k]:4.1f}")
