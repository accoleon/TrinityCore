"""draw.py RUN...: each gather of 8 or more new creatures (first hits within 11 s of each other): seconds from the first to the last first hit, creatures, the tank's yards and yards a second, seconds it stands (under 2 yd/s), seconds a creature, packs."""
import sys,math,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; KS=sys.argv[1:]
sys.argv=["x",T+"work/j","/dev/null",*KS]; exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
S=C.defaultdict(list)
for K in KS:
    d=load(K); tk=d["pos"][d["tank"]]
    for us in gathers(d):
        a,b=us[0]["start"],us[-1]["start"]
        if len(us)<8 or any(x[0]<=a<=(x[1] or 0) for x in d["boss"].values()): continue
        yd=path(tk,a,b); st=0; n=0
        for s in range(int(a),int(b)):
            p,q=at(tk,s),at(tk,s+1); st+= q[0]>p[0] and math.hypot(p[1]-q[1],p[2]-q[2])/(q[0]-p[0])<2
        xs=[u["pos"] for u in us if u["pos"]]; spread=max((math.hypot(p[0]-q[0],p[1]-q[1]) for p in xs for q in xs),default=0)
        S["ours" if len(K)==2 else "ref"].append((b-a,len(us),yd,st,spread))
        print(K,f"{a:.0f}-{b:.0f} {b-a:4.0f} s {len(us):2} creatures {yd:4.0f} yd {yd/max(1,b-a):.1f} yd/s stands {st:2} s  spawn spread {spread:.0f} yd  {(b-a)/len(us):.1f} s a creature  packs "+" ".join(dict.fromkeys(u['pack'] or '?' for u in us)))
for k,v in S.items():
    m=lambda i:sorted(x[i] for x in v)[len(v)//2]
    print(k,len(v),"gathers; median s",round(m(0)),"creatures",m(1),"yd",round(m(2)),"stands",m(3),"; sum s/sum creatures",round(sum(x[0] for x in v)/sum(x[1] for x in v),2),"sum yd / sum s",round(sum(x[2] for x in v)/sum(x[0] for x in v),1),"stand share",round(sum(x[3] for x in v)/sum(x[0] for x in v),2))
