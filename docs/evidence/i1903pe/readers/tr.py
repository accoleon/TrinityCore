"""tr.py KEY FROM TO [cut]: the gather's rows and each member's place every 2 s."""
import sys,pickle,json,math,collections as C
K,A,Z=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); cut=int(sys.argv[4]) if len(sys.argv)>4 else 250
d=json.load(open(f"/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/work/j/{K}.json")); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]
import bisect
def at(p,t):
    i=bisect.bisect_left(p,[t]); return min((p[j] for j in (i-1,i) if 0<=j<len(p)),key=lambda q:abs(q[0]-t))
real=[u for u in d["units"] if u["forces"] or u["entry"]==241809]
L=[]
for t in range(int(A),int(Z),2):
    T=at(d["pos"]["Blood"],t); n=sum(1 for u in real if u["first"]<=t<(u["death"] or 0))
    L.append((t,f"---- live {n} tank ({T[1]:.0f},{T[2]:.0f}) "+" ".join(f"{m[:4]} {math.hypot(p[1]-T[1],p[2]-T[2]):.0f}yd({p[1]:.0f},{p[2]:.0f})" for m in ("Arms","Subtlety","Elemental","Holy") for p in [at(d["pos"][m],t)])))
SK={"group","instance_id","chain","tank_hp_pct"}
W={"pull.chain","pull.walk_plan","pull.pull","lead.regroup","pull.leftover","follow.follow","follow.stop","pull.healer_hold","pull.stand","pull.route_pull","owner.claim","pull.patrol_wait","pull.route_skip"}
last=None
for e in ev:
    if A<=e[0]<Z and e[2] in W:
        r={k:(round(v,1) if isinstance(v,float) else v) for k,v in e[5].items() if k not in SK}; k=(e[1],e[2],r.get("result"),r.get("why"))
        if k==last and e[2]!="pull.chain": continue
        last=k; L.append((e[0],f"{e[1][:5]} {e[2]} {r}"[:cut]))
for t,s in sorted(L,key=lambda x:x[0]): print(f"{t:.1f} {s}")
