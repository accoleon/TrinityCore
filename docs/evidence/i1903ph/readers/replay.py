"""replay.py KEY...: the recorded draws of 8 or more against the new rules: seconds of walk lost (1 - speed / the running speed at that moment) in the pauses the rules remove, and which of the recorded take-backs a ranged cast had done.
A window of `pull.secure` is walked through for its first 1.5 s, or 2.5 s with Dark Command or Death Grip ready (8 s and 25 s since the last cast); a `draw` costs no stop unless it is the last before a regroup. Upper bound: other movers are not modelled."""
import sys
KS=sys.argv[1:]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
R={56222,49576,195292,108199}; T=C.Counter(); D=0; Y=0
for K in KS:
    d=load(K); tk=d["pos"][d["tank"]]; ev=[e for e in pickle.load(open(W+K+".pkl","rb"))["ev"] if e[1]==d["tank"]]; cs=[(t,x) for t,m,x in d["casts"] if m==d["tank"]]; da=[t for t,x in cs if x==48265]; dt=.1
    G=[(u[0]["start"],u[-1]["start"]) for u in gathers(d) if len(u)>=8 and not any(x[0]<=u[0]["start"]<=(x[1] or 0) for x in d["boss"].values())]
    inn=lambda t:any(a<=t<=b for a,b in G); cut=set(); o=None; ch=[e for e in ev if e[2]=="pull.chain"]
    for e in ev:
        if e[2]!="pull.secure": continue
        if e[5]["result"]=="begin": o=e; continue
        if not o: continue
        a,b=o[0],e[0]; ready=any(not any(a-cd<t<a for t,x in cs if x==sp) for sp,cd in((56222,8),(49576,25))); end=min(b,a+(2.5 if ready else 1.5))
        T["windows"]+=1; hit=[x for t,x in cs if a-1.5<=t<=end+.3 and x in R]; near=[x for t,x in cs if a-1.5<=t<=end+.3 and x==50842]
        T["turned with a ranged cast in the walked part" if hit else "with Blood Boil only" if near else "no cast in it, over within the walked part" if b<=end+.05 else "no cast in it, the puller turns back as before"]+=1
        cut|={round(a/dt)+i for i in range(int((end-a)/dt))}; T["s secure in all"]+=b-a; T["s walked through"]+=end-a; o=None
    for i,e in enumerate(ch):
        if e[5]["result"]=="draw":
            n=next((x for x in ch[i+1:] if x[5]["result"] in("target","regroup","stand")),None)
            if n and n[5]["result"]=="target": cut|={round(e[0]/dt)+j for j in range(int(min(1.0,max(.4,n[0]-e[0]))/dt))}
    for c in cut:
        t=c*dt
        if not inn(t): continue
        p,q=lin(tk,t),lin(tk,t+dt); v=math.dist(p,q)/dt; full=9.1 if any(0<=t-x<10 for x in da) else 7.0; D+=dt*max(0,1-v/full)
    for a,b in G: T["s of draws"]+=b-a; Y+=sum(math.dist(lin(tk,s),lin(tk,s+1)) for s in range(int(a),int(b)))
n=len(KS); S=T["s of draws"]
for k,v in T.items(): print(f"{v/n:6.1f} a key  {k}")
print(f"draws of 8 or more: {S/n:.0f} s a key at {Y/S:.1f} yd/s; walk lost in the removed pauses {D/n:.1f} s a key -> {(S-D)/n:.0f} s at {Y/(S-D):.1f} yd/s")
