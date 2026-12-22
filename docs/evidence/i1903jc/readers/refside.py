# Each stored drop along the line from Nalorakk to his tank at the next Onslaught (positive: the tank's side), and the boss's distance from the floor's centre
import sys,glob,math,statistics as S,collections as C,os
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903jc/tree/docs/evidence/i1903dw/scripts"); os.chdir(os.path.dirname(os.path.abspath(__file__)))
from echo import load
A=C.defaultdict(list); H=C.defaultdict(list)
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    if d["key"]<18: continue
    n=C.Counter(e["targetID"] for e in d["taken"] if e.get("abilityGameID")==1297797); tank=n.most_common(1)[0][0]
    O=sorted((e["timestamp"],e["x"]/100,e["y"]/100) for e in ev if e.get("abilityGameID")==1297792 and e["type"] in("cast","begincast") and e.get("x") and e.get("resourceActor")==1)
    t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)-5000
    for v in echoes.values():
        o=next((o for o in O if o[0]>v["t"]),None)
        if not o or not v["pos"]: continue
        a=at(tank,o[0])
        if not a: continue
        r=math.dist(a,o[1:]) or 1; u=((a[0]-o[1])/r,(a[1]-o[2])/r); p=(v["pos"][0]-o[1],v["pos"][1]-o[2])
        k=sum(1 for x in O if x[0]<o[0]); A[k//3].append(p[0]*u[0]+p[1]*u[1]); H[k//3].append(abs(p[0]*u[1]-p[1]*u[0]))
for k in sorted(A): v=sorted(A[k]); h=sorted(H[k]); print("Onslaughts from",k*3+1,"n",len(v),"along q1/med/q3 %.0f %.0f %.0f"%tuple(S.quantiles(v,n=4)),"tank's side",sum(x>0 for x in v),"| across med %.0f"%S.median(h),"tank's side and across<8:",sum(x>0 and y<8 for x,y in zip(A[k],H[k])))
