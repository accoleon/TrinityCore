"""choose.py GUIDE: every choice of the optional packs whose forces end at 731-745: burn of the gathers (cut at 16 creatures) and walk, mean of aa, ab, ad."""
exec(open("project.py").read().split("res={}")[0])
import itertools
F={241869:28,241814:7,241872:9,241874:5,241876:7,245146:25,241816:7,245752:7,244889:35,245190:5,245143:5,245855:25,245139:7,241911:7,241808:8,250478:50,241813:5,245145:6}
fo=lambda p:sum(F.get(int(SP[s]["id"]),0) for s in P[p])
GA=["1 k8 k6 k4 2 k7 3 5".split(),"6 7".split(),["8"],["9","4"],"12 10 11 14 k16 15 13".split(),"16 17 18 19 20 21 k20 23 22 24".split(),"25 26 27 28".split(),["29"],["30","31"],["32","33"],["34"],["35"]]
OPT="k8 k6 k4 k7 5 8 11 k16 16 k20 24".split()
c={p:centre(p) for g in GA for p in g}
D=lambda a,b: 0 if math.dist(c[a][:2],c[b][:2])>450 or abs(c[a][2]-c[b][2])>70 else math.dist(c[a],c[b])*1.15
from functools import lru_cache
@lru_cache(None)
def B(ps,cap=16):
    t=0
    for r,_ in KEY.values():
        part=[]
        for p in ps:
            if part and len(part)+len(P[p])>cap: t+=burn(part,r); part=[]
            part=part+P[p]
        if part: t+=burn(part,r)
    return t/3
if __name__=="__main__":
    rows=[]
    for bits in itertools.product((0,1),repeat=len(OPT)):
        off={o for o,b in zip(OPT,bits) if not b}
        g=[tuple(p for p in x if p not in off) for x in GA]; f=sum(fo(p) for x in g for p in x)
        if not 731<=f<=752 or 'k20' in off: continue
        seq=[p for x in g for p in x]; yd=sum(D(a,b) for a,b in zip(seq,seq[1:])); t=sum(B(x) for x in g if x)
        rows.append((t+yd/7,t,yd,f,sorted(set(OPT)-off)))
    rows.sort(key=lambda r:r[0])
    for r in rows[:12]: print("%.0f s | burn %.0f | walk %.0f yd | %d forces | %s"%(*r[:4]," ".join(r[4])))
    for want in ({"5","8","11","16","24"},{"k8","k6","k4","k7","k20"}):
        off=set(OPT)-want; g=[tuple(p for p in x if p not in off) for x in GA]; seq=[p for x in g for p in x]; yd=sum(D(a,b) for a,b in zip(seq,seq[1:])); t=sum(B(x) for x in g if x)
        print("check",sorted(want),"%.0f s | burn %.0f | walk %.0f | %d"%(t+yd/7,t,yd,sum(fo(p) for p in seq)))
