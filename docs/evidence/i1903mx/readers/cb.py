"""Corrupted Blood 434574 and the beast's swing per target over the owner's attack power x (1 + versatility)."""
exec(open("bb.py").read().split('print("BB casts"')[0])
import bisect
A=sorted((f(e),e["attackPower"]) for e in r.events("Casts") if e.get("sourceID")==t and e.get("attackPower"))
T=[a for a,_ in A]
H=C.defaultdict(list)
for e in r.events("DamageDone"):
    if e.get("sourceID")!=t and e["abilityGameID"] in(434574,1) and e.get("petOwner",None) in (t,None): H[e["abilityGameID"],e["sourceID"],round(f(e),1)].append(e)
S=C.defaultdict(list)
for (ab,src,x),v in H.items():
    if ab!=434574: continue
    i=bisect.bisect_right(T,x)-1
    for e in v: S[len(v)>1 and (len(v)>4 and "5+" or "2-4") or "1",e.get("hitType")].append((e.get("unmitigatedAmount",0),e["amount"]+e.get("absorbed",0),A[i][1]))
for k,v in sorted(S.items(),key=str): print("targets",k[0],"hitType",k[1],"n",len(v),"unmitigated",round(st.median(a for a,_,_ in v)),"amount",round(st.median(b for _,b,_ in v)),"owner AP",round(st.median(c for *_,c in v)),"unmitigated / (1.3125 AP)",round(st.median(a/c/1.3125 for a,_,c in v),2),"amount /",round(st.median(b/c/1.3125 for _,b,c in v),2))
