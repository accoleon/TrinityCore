exec(open("bb.py").read().split('print("BB casts"')[0])
B=[e for e in r.events("Buffs") if e.get("targetID")==t]
def iv(k):
    o=[];s=None
    for e in B:
        if e["abilityGameID"]==k:
            if e["type"]=="applybuff": s=f(e)
            elif e["type"]=="removebuff" and s is not None: o.append((s,f(e))); s=None
    return o
bp=iv(1265968); ec=iv(1265982); up=lambda I,x:any(a<x-.02<b+.03 for a,b in I)
print("BB casts: (empowered, echo waiting)",C.Counter((up(bp,x),up(ec,x)) for x in bb))
prev=lambda x:[s for y,s in cs if y<x-.05 and s in(206930,433895,49998,50842,43265,195182,195292)][-1:]
R=[(f(e),[x["amount"] for x in e.get("classResources",[]) if x.get("type")==5]) for e in r.events("Casts") if e["type"]=="cast" and e["sourceID"]==t and any(x.get("type")==5 for x in e.get("classResources",[]))]
import bisect
T=[x[0] for x in R]; n=C.Counter()
for x in bb:
    i=bisect.bisect_right(T,x)
    if i<len(R): n[R[i][1][0],up(bp,x)]+=1
print("runes at the next rune cast after a BB (runes, empowered)",sorted(n.items()))
gcd=[x for x in cs if x[1] in(206930,433895,49998,50842,43265,195182,195292,49028,46585)]
print("GCD casts",len(gcd),"gaps over 2.5 s in fights",sum(2.5<b[0]-a[0]<8 for a,b in zip(gcd,gcd[1:])))
RP=[(f(e),[x["amount"]/10 for x in e.get("classResources",[]) if x.get("type")==6]) for e in r.events("Casts") if e["type"]=="cast" and e["sourceID"]==t and e["abilityGameID"]==49998]
print("RP at Death Strike",[round(x) for x in st.quantiles([y[0] for _,y in RP if y],n=10)])
