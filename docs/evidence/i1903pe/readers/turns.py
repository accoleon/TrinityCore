"""turns.py KEY...: during the draws (creatures fight, before the stand), the creatures that attack another member than the tank, by the distance of the nearest dealer/healer to the tank; and each member's damage taken a second then."""
import sys,pickle,json,math,bisect,collections as C
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"; KS=sys.argv[1:]
A=C.defaultdict(lambda:[0,0,0,0,0]); ex=0
def at(p,t):
    i=bisect.bisect_left(p,[t]); return min((p[j] for j in (i-1,i) if 0<=j<len(p)),key=lambda q:abs(q[0]-t))
for K in KS:
    d=json.load(open(T+f"work/j/{K}.json")); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; on=False
    for t,m,f,x,y,p in ev:
        if f=="pull.chain" and p["result"]=="begin": on=True
        elif f=="pull.chain" and p["result"]=="stand": on=False
        elif f=="pull.stand_pack" and on and p["fighting"]>=3:
            for who in ("dealers","healer"):
                ms=[x for x in ("Arms","Subtlety","Elemental") ] if who=="dealers" else ["Holy"]
                y0=sorted(math.hypot(q[1]-p["tank_x"],q[2]-p["tank_y"]) for q in (at(d["pos"][z],t) for z in ms))[len(ms)//2]
                k="<=15" if y0<=15 else "15-30" if y0<=30 else "30-60" if y0<=60 else ">60"
                a=A[who,k]; a[0]+=1; a[1]+=p["fighting"]; a[2]+=p["fighting"]-p["on_tank"]; a[3]+=(p["fighting"]-p["on_tank"]>0); a[4]+=p["tank_hp_pct"]
print("who, median yd to the tank | samples | creatures fighting | not on the tank, share | samples with one off the tank | tank health")
for k in ((w,b) for w in("dealers","healer") for b in("<=15","15-30","30-60",">60")):
    a=A[k]; 
    if a[0]: print(*k,a[0],f"{a[1]/a[0]:.1f}",f"{a[2]/a[0]:.2f}",f"{a[2]/a[1]:.0%}",f"{a[3]/a[0]:.0%}",f"{a[4]/a[0]:.0f}",sep=" | ")
