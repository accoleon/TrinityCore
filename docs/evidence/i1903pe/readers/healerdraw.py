"""healerdraw.py RUN...: the healer by seconds to the last first hit of a gather (8+ living): casts/s, damage k/s, hits/s, and its three most cast spells."""
import sys,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; KS=sys.argv[1:]; NM={}
for l in open("work/spells.tsv"):
    q=l.rstrip("\n").split("\t")
    if len(q)>1 and q[0].isdigit(): NM[int(q[0])]=q[1]
sys.argv=["x",T+"work/j","/dev/null",*KS]; exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
W=[(-25,-15),(-15,-5),(-5,0),(0,5),(5,10),(10,20)]
for K in KS:
    d=load(K); hs=[m for m,r in d["members"].items() if r=="healer"]
    if not hs: continue
    h=hs[0]; real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; o=[C.Counter() for _ in W]; sp=[C.Counter() for _ in W]; n=0
    for us in gathers(d):
        b=us[-1]["start"]
        if sum(u["start"]<=b<u["death"] for u in real)<8 or len(us)<4 or any(x[0]<=b<=(x[1] or 0) for x in d["boss"].values()): continue
        n+=1
        for t,m,x in d["casts"]:
            if m==h:
                for k,(a,z) in enumerate(W):
                    if a<=t-b<z: o[k]["c"]+=1; sp[k][x]+=1
        for r in d["done"]:
            if r[1]==h:
                for k,(a,z) in enumerate(W):
                    if a<=r[0]-b<z: o[k]["d"]+=r[5]; o[k]["h"]+=1
    if n: print(K,h,n,"gathers |"," | ".join(f"{a}..{z}: {o[k]['c']/n/(z-a):.2f} casts {o[k]['d']/1e3/n/(z-a):.0f}k {o[k]['h']/n/(z-a):.1f} hits ["+", ".join(f"{NM.get(s,s)} {c/n:.1f}" for s,c in sp[k].most_common(4))+"]" for k,(a,z) in enumerate(W)))
