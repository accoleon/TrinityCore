from echo import *
import itertools, numpy as np
from scipy.optimize import linear_sum_assignment as lsa
F=[]
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    zid=[a["id"] for a in d["actors"] if a.get("gameID")==246409]
    for i,(a,b) in enumerate(fur):
        act=sorted([E for E in echoes.values() if E["t"]<a and E["pos"] and sum(1 for x in fur if E["t"]<x[0]<=a)<=2],key=lambda E:E["t"])
        # fight-wide index by Maul group
        g=[];
        for E in act:
            if not g or E["t"]-g[-1][0]["t"]>5000: g.append([])
            g[-1].append(E)
        hits=[]
        for e in ev:
            if e.get("abilityGameID")==1243408 and e["type"]=="damage" and a<=e["timestamp"]<=b+300:
                p=(e["x"]/100,e["y"]/100) if e.get("x") else at(e["targetID"],e["timestamp"])
                if p: hits.append(((e["timestamp"]-a)/1000,p))
        if hits and all(len(x)==3 for x in g) and len(act) in(6,12) and len(hits)>=len(act)-1: F.append((d["key"],i,g,hits,(b-a)/1000))
print(len(F),"furies")
def cost(s0,gp,v,lead,rev=False):
    tot=0;n=0;res=[]
    for key,i,g,hits,dur in F:
        gg=g[::-1] if rev else g
        C=np.zeros((len(hits),sum(map(len,gg)))); 
        best=0
        # slots within a Maul group are unordered: assign hits->group members by time order permutations
        k=0;cols=[]
        for G in gg:
            cols.append((k,G)); k+=len(G)
        # cost for hit h, echo e at the middle slot, refined by permutation
        def total(perms):
            M=np.array([[abs(t-(s0+gp*(base+perm[j])+max(0,math.dist(E["pos"],p)-lead)/v)) for (base,G),perm in zip(cols,perms) for j,E in enumerate(G)] for t,p in hits])
            M=np.minimum(M,4); r,c=lsa(M); return M[r,c].sum()
        perms=[(0,1,2)]*len(cols); cur=total(perms)
        for q in range(len(cols)):
            for pr in itertools.permutations(range(3)):
                T=perms[:q]+[pr]+perms[q+1:]; c=total(T)
                if c<cur: cur=c;perms=T
        tot+=cur;n+=len(hits)
    return tot/n
ALL=F
tab={}
for v,cands in {5:[(0,1.0),(.5,1.0),(1,1.0),(0,1.1)],7:[(1,1.0),(1,1.1),(1.5,1.0),(.5,1.1)],10:[(2,1.0),(2,1.05),(2,1.1),(2.5,1.0)],14:[(3,1.0),(3,1.05),(2.5,1.1),(2.75,1.0)],20:[(3.5,1.0),(3.25,1.0),(3.25,1.05)]}.items():
    best=min((cost(a,g,v,2.0),a,g) for a,g in cands); per=[]
    for f in ALL:
        F=[f]; per.append(cost(best[1],best[2],v,2.0))
    F=ALL; tab[v]=per; print(v,best)
for a,b in((7,14),(10,14),(5,14),(14,20)): print(a,"vs",b,"furies where",b,"fits better:",sum(x>y for x,y in zip(tab[a],tab[b])),"of",len(ALL))
h=[p for f in ALL for p in f[3]]
