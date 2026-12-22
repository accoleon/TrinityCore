from lib import *
import math
SP=pickle.load(open("work/sp.pkl","rb")); W={241869,241872,241874,241876,241911,250478}
SH=[(4423.1,-5575.2,6.3,5.2,1),(4402.7,-5531.5,4.1,4.4,2),(4423.1,-5506.5,9.4,9.2,3),(4517.7,-5538.7,11.7,9.0,4),(4499.0,-5533.3,10.4,14.8,4),(4523.4,-5498.2,9.6,9.2,4),(4533.6,-5515.9,7.1,12.1,4),(4456.5,-5457.8,8.3,7.3,5),(4467.9,-5394.1,5.3,4.9,6),(4488.1,-5344.6,3.6,3.5,7),(4539.8,-5375.1,16.9,6.5,8)]
al=pickle.load(open("work/allu.pkl","rb")); near=C.defaultdict(list); far=[]
for g,L in al.items():
    for n in N:
        us=[u for u in L if u[0]==n]; ss=[s for s in SP if s[1]==g]
        # greedy one-to-one
        pairs=sorted((math.hypot(u[2]-s[2],u[3]-s[3]),u[4],s[0]) for u in us for s in ss); U=set();S_=set()
        for d,u,s in pairs:
            if u in U or s in S_: continue
            U.add(u);S_.add(s); near[s].append((round(d,1),n))
print("spawn entry x y | runs | distance of the unit at its first hit, nearest / median")
for s in SP:
    if s[1] in W: v=sorted(near[s[0]]); print(s[0],s[1],round(s[2]),round(s[3]),"|",len(v),"|",(v[0][0],v[len(v)//2][0]) if v else "-","" if len(v)>=7 or not v else ",".join(x[1] for x in v))
print("where the tank fights (median place each 10 s, sheltered patch or -)")
for n in N:
    r=run(n); tank=[p for p,x in r["roles"].items() if x=="tank"][0]
    H=[(h[0],h[10],h[11]) for h in r["hits"] if h[3]==tank and h[10] and h[1][0] in W]
    B=C.defaultdict(list)
    for t,x,y in H: B[int(t//10)].append((y,-x))
    out=[]
    for b in sorted(B):
        x=S.median(p[0] for p in B[b]); y=S.median(p[1] for p in B[b]); q=[s[4] for s in SH if ((x-s[0])/s[2])**2+((y-s[1])/s[3])**2<=1]
        out.append(f"{b*10}:({x:.0f},{y:.0f}){'s'+str(q[0]) if q else '-'}")
    print(n," ".join(out))
