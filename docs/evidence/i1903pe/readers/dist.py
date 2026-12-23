"""dist.py RUN...: median and 80th percentile yards of each dealer and the healer to the tank by seconds before/after a gather's last first hit (8+ living then), and the share of seconds over 30 and 45 yd."""
import sys,math,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; KS=sys.argv[1:]
sys.argv=["x",T+"work/j","/dev/null",*KS]; exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
W=[(-20,-15),(-15,-10),(-10,-5),(-5,0),(0,5),(5,10),(10,15)]
def one(K):
    d=load(K); real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; o=C.defaultdict(list)
    for us in gathers(d):
        b=us[-1]["start"]; al=[u for u in real if u["start"]<=b<u["death"]]
        if len(al)<8 or len(us)<4 or any(x[0]<=b<=(x[1] or 0) for x in d["boss"].values()): continue
        for m in d["members"]:
            if m==d["tank"]: continue
            for k,(x,y) in enumerate(W):
                for s in range(x,y):
                    p,q=at(d["pos"][m],b+s),at(d["pos"][d["tank"]],b+s)
                    if abs(p[0]-b-s)<2.5 and abs(q[0]-b-s)<2.5: o["heal" if d["members"][m]=="healer" else "dps",k].append(math.hypot(p[1]-q[1],p[2]-q[2]))
    return o
for g in (KS[:-6],KS[-6:]) if len(KS)>8 else [KS]:
    for K in g:
        o=one(K)
        for r in ("dps","heal"): print(K,r," / ".join(f"{sorted(v)[len(v)//2]:3.0f} {sorted(v)[int(len(v)*.8)]:3.0f} {sum(x>30 for x in v)/len(v):4.0%} {sum(x>45 for x in v)/len(v):4.0%}" for k in range(7) for v in [o[r,k] or [0]]))
