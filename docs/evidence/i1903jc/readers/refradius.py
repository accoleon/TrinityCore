"""refradius.py: Echoing Maul's reach in the stored kills: each member's yards from the centre of each area (a standing Echo, a mark bearer) as it lands, and whether 1242887 struck it then."""
import sys,glob,math,collections as C
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903jc/tree/docs/evidence/i1903dw/scripts")
from echo import load
H=C.Counter();N=C.Counter();rows=[]
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    hits=[e for e in d["taken"] if e.get("abilityGameID")==1242887 and e["type"]=="damage"]
    lands=sorted({e["timestamp"]//400 for e in hits}); L=[]
    for e in sorted(hits,key=lambda e:e["timestamp"]):
        if not L or e["timestamp"]-L[-1][0]>3000: L.append([e["timestamp"],[]])
        L[-1][1].append(e)
    E=[v for v in echoes.values() if v["pos"]]
    for t,hs in L:
        struck=C.Counter(e["targetID"] for e in hs)
        areas=[(v["pos"],"Echo",None) for v in E if v["t"]<t-2500 and v["end"]>t]+[(v["pos"],"mark",v["bearer"]) for v in E if abs(v["t"]-t)<1500]
        for p in P:
            a=at(p,t,700)
            if not a: continue
            ds=[(math.dist(a,c),k,b) for c,k,b in areas if b!=p]
            if not ds: continue
            m=min(ds); own=any(b==p for _,_,b in areas); extra=struck[p]-(1 if own else 0)
            N[int(m[0]*2)/2]+=1; H[int(m[0]*2)/2]+=extra>0
            if 6<m[0]<11: rows.append((round(m[0],2),extra,m[1],d["key"]))
for b in sorted(N):
    if b<14: print(b,"n",N[b],"struck by it",H[b])
print([r for r in sorted(rows) if r[1]>0][-8:]); print([r for r in sorted(rows) if r[1]<=0][:14])
