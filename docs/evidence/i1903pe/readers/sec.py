"""sec.py KEY FROM TO: per second: living, units within 8/15/30 yd of the tank, tank speed and casts, each dealer's distance to the tank, creatures within 8 yd of it, targets struck, damage, casts."""
import sys,pickle,json,math,bisect,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; K,A,Z=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
sys.argv=["x",T+"work/j","/dev/null",K]; exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
import csv
d=load(K); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]
SN={}
try:
    for l in open("work/spells.tsv"): a,b=l.rstrip("\n").split("\t"); SN[int(a)]=b
except Exception: pass
sp=[e for e in ev if e[2]=="pull.stand_pack"]; dm=C.defaultdict(C.Counter); tg=C.defaultdict(lambda:C.defaultdict(set))
for t,s,x,en,k,a in d["done"]: dm[s][int(t)]+=a; tg[s][int(t)].add(k)
cs=C.defaultdict(lambda:C.defaultdict(list))
for t,s,x in d["casts"]: cs[s][int(t)].append(SN.get(x,str(x))[:14])
for t in range(A,Z):
    L=[u for u in real if u["start"]<=t<u["death"]]; r=[e for e in sp if t<=e[0]<t+1]; un=[]
    if r:
        q=r[0][5]; tx,ty=q["tank_x"],q["tank_y"]; un=[tuple(map(float,x.split(":")[1:3])) for x in q["units"].split(";") if x]
    else:
        p=at(d["pos"][d["tank"]],t); tx,ty=p[1],p[2]
    p0,p1=at(d["pos"][d["tank"]],t-.5),at(d["pos"][d["tank"]],t+1); v=math.hypot(p0[1]-p1[1],p0[2]-p1[2])/max(.5,p1[0]-p0[0])
    n=lambda x,y,r_:sum(1 for a in un if math.hypot(a[0]-x,a[1]-y)<=r_)
    print(f"{t} live{len(L)} seen{len(un)} t8/15/30 {n(tx,ty,8)}/{n(tx,ty,15)}/{n(tx,ty,30)} v{v:.0f} {'STAND' if r and r[0][5]['stand'] else ''} {r[0][5]['step'] if r else ''}")
    for m in d["members"]:
        x=at(d["pos"][m],t+.5); print(f"      {m:9} tk{math.hypot(x[1]-tx,x[2]-ty):4.0f} n8 {n(x[1],x[2],8):2} hit{len(tg[m][t]):2} {dm[m][t]/1e3:6.0f}k ",",".join(cs[m][t]))
print("--- events")
SK={"group","instance_id"}
for e in ev:
    if A<=e[0]<Z and e[2] in ("target.threat_hold","target.assist","metrics.idle_gap","pull.chain","pull.stand","controller.burst_schedule","owner.claim","pull.melee_gate","controller.order","rotation.cast_refused","follow.stop","follow.follow","walk","encounter.walk","encounter.move","spacing.step_back","shelter.target","steer.leg"): print(f"{e[0]:.1f}",e[1],e[2],str({k:(round(v,1) if isinstance(v,float) else v) for k,v in e[5].items() if k not in SK})[:260])
