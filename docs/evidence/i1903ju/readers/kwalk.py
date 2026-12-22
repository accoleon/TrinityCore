# kwalk.py KEYMIN: the kills' bearers along the line boss -> tank (of the next Onslaught): at the mark, at the drop; walk length
import sys,glob,math,collections as C,statistics as S
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903ju/tree/docs/evidence/i1903dw/scripts")
from echo import load
A=C.defaultdict(list)
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    if d["key"]<int(sys.argv[1]): continue
    n=C.Counter(e["targetID"] for e in d["taken"] if e.get("abilityGameID")==1297797)
    if not n: continue
    tank=n.most_common(1)[0][0]; t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)-5000
    On=[]
    for e in ev:
        if e.get("abilityGameID")==1297792 and e["type"] in("cast","begincast") and e.get("x") and e.get("resourceActor")==1 and (not On or e["timestamp"]-On[-1][0]>9000):
            a=at(tank,e["timestamp"]); b=(e["x"]/100,e["y"]/100)
            if a: r=math.dist(a,b) or 1; On.append((e["timestamp"],b,((a[0]-b[0])/r,(a[1]-b[1])/r)))
    for v in echoes.values():
        nx=[o for o in On if o[0]>v["t"]]
        if not nx or not v["pos"]: continue
        o=nx[0]; s=at(v["bearer"],v["t"]-3900); tk=at(tank,v["t"]-3900); b,u=o[1],o[2]
        al=lambda p:(p[0]-b[0])*u[0]+(p[1]-b[1])*u[1]
        cyc="first" if v["t"]-t0<12000 else "second" if ((v["t"]-t0)/1000-5)%65>20 else "after Fury"
        if s: A[cyc+" at mark"].append(al(s)); A[cyc+" walk"].append(math.dist(s,v["pos"]))
        if tk: A[cyc+" tank at mark"].append(al(tk))
        A[cyc+" at drop"].append(al(v["pos"])); A[cyc+" drop from boss"].append(math.dist(v["pos"],b))
for k in sorted(A): print("%-24s"%k,"n",len(A[k]),"q1/med/q3",*[round(x) for x in S.quantiles(A[k],n=4)],"positive",sum(x>0 for x in A[k]))
