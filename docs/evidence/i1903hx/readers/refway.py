"""refway.py: the reference tanks' way from the key's start to route pull 12 and from route pull 17 to 21 (24 stored logs, i1903hq's extract.py and place.py).
Per creature: when it joined after the leg's first creature, who began (tank / member spell, or it came by itself), how far the tank stood then; and for the ones the tank
passed before they fought, the nearest it came (logged places, lines of up to 3 s between them; 2 yd or more of height is not looked at)."""
import pickle, math, csv, sys, statistics as st
from collections import defaultdict, Counter
from lib import *
from geometry import spawns
SP={s["guid"]:s for s in spawns()}; M=pickle.load(open(WORK/"match.pkl","rb"))
PULL={int(r["spawn_id"]):int(r["pull"]) for r in csv.DictReader(open(sys.argv[1]),delimiter="\t") if r["difficulty_id"]=="8"}
NAME={241813:"Gatherer",241814:"Tender",241816:"Striker",245752:"Striker",241808:"Matriarch",241809:"Yearling",245855:"Spirit",241874:"Frostfang",241872:"Mauler",241876:"Revenant",241911:"Rumbler",241869:"Avatar",250478:"WinterSquall"}
def tankpath(r):
    t=[p for p,i in r["players"].items() if i["role"]=="tank"][0]; q=r["players"][t]["pos"]; out=[]
    for a,b in zip(q,q[1:]+[None]):
        out.append(a[:3])
        if b and 0.3<b[0]-a[0]<=3:
            n=int((b[0]-a[0])/0.2)
            out+=[(a[0]+(b[0]-a[0])*j/n,a[1]+(b[1]-a[1])*j/n,a[2]+(b[2]-a[2])*j/n) for j in range(1,n)]
    return t,out
def at(path,t):
    q=min(path,key=lambda p:abs(p[0]-t)); return q if abs(q[0]-t)<1.5 else None
R={}
for x in sorted(M,key=lambda x:-runs()[x]):
    r=pickle.load(open(WORK/f"run-{x}.pkl","rb")); tank,path=tankpath(r); J={}
    for k,(g,yd,t1,tp) in M[x].items():
        u=r["units"][k]; e=[e for e in u["ev"] if e[0]<=t1+0.05]
        hit=[e for e in e if e[1]=="hit"]; by="tank" if any(h[2]==tank for h in hit) else "member" if hit else "itself"
        if hit and hit[0][2] not in r["players"]: by="pet"
        J[g]=(t1,by,hit[0][3] if hit else "",u.get("death"),yd)
    R[x]=(r,tank,path,J)
def leg(name,pulls,start):
    print(f"\n==== {name}")
    P=defaultdict(list); Q=defaultdict(list)
    for x,(r,tank,path,J) in R.items():
        own=[(J[g][0],g) for g in J if PULL.get(g) in pulls and J[g][4]<=25]
        if len(own)<5: continue
        t0=min(own)[0] if start is None else start(J)
        if t0 is None: continue
        t1=max(J[g][3] or J[g][0] for _,g in own); lo=t0-(25 if start is None else 0)
        for g,s in SP.items():
            if g in J and J[g][4]>25: continue
            near=[(math.hypot(p[1]-s["x"],p[2]-s["y"]),p[0]) for p in path if lo<=p[0]<=(min(t1,J[g][0]) if g in J else t1)]
            mate=min([J[h][0] for h in J if h==g or (s["lead"] and SP[h]["lead"]==s["lead"])],default=None)
            if g in J and lo<=J[g][0]<=t1:
                p=at(path,J[g][0]); P[g].append((J[g][0]-t0,J[g][1],J[g][2],math.hypot(p[1]-s["x"],p[2]-s["y"]) if p else None,x))
            near=[n for n in near if mate is None or n[1]<mate-3]
            if near and min(near)[0]<30: Q[g].append((min(near)[0],(J[g][0]-min(near)[1]) if g in J else None,x))
    n=len(R); print("creatures fought in it: pull | creature | runs | joins after the first creature, s (median, min-max) | begun by tank/member/itself | tank yd at the start of its fight (median)")
    for g in sorted(P,key=lambda g:st.median(v[0] for v in P[g])):
        v=P[g]; c=Counter(a[1] for a in v); d=[a[3] for a in v if a[3] is not None]; s=[a[0] for a in v]
        print(f"{PULL.get(g,'-'):>3} | {NAME.get(SP[g]['entry'],SP[g]['entry'])} {str(g)[-3:]} | {len(v):2} | {st.median(s):5.1f} ({min(s):.0f}-{max(s):.0f}) | {c['tank']}/{c['member']+c['pet']}/{c['itself']} | {st.median(d) if d else -1:.0f} | {Counter(a[2] for a in v if a[2]).most_common(2)}")
    print("nearest pass of the tank more than 3 s before the creature fought: pull | creature | yd by run, sorted (s until it fought; - never)")
    for g in sorted(Q,key=lambda g:min(Q[g])[0]):
        v=sorted(Q[g],key=lambda a:a[0]); print(f"{PULL.get(g,'-'):>3} | {NAME.get(SP[g]['entry'],SP[g]['entry'])} {str(g)[-3:]} | "+" ".join(f"{a[0]:.0f}({'-' if a[1] is None else round(a[1])})" for a in v[:10]))
leg("key's start to route pull 12",set(range(1,13)),None)
def after17(J):
    t=[J[g][3] or J[g][0] for g in J if PULL.get(g) in (16,17)]; return max(t) if t else None
leg("route pull 17 to 21",set(range(18,22)),after17)
x="26582959" if "26582959" in R else 26582959
r,tank,path,J=R[x]; print("\n==== 26582959 (+24): the tank second by second, creatures as they join (who began)")
for lo,hi in ((8,45),(105,126),(634,700),(776,800)):
    for t in range(lo,hi):
        p=at(path,t); j=[f"{NAME.get(SP[g]['entry'],SP[g]['entry'])} {str(g)[-3:]} p{PULL.get(g,'-')} {J[g][1]} {J[g][2]}" for g in J if t<=J[g][0]<t+1 and J[g][4]<=60]
        print(t,f"({p[1]:.0f},{p[2]:.0f})" if p else "-","; ".join(j))
