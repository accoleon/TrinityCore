from fit import *
Rall=[r for r in table(F) if r["n"]>=1 and r["seed"]>0]
P=collections.defaultdict(lambda:collections.defaultdict(list))
for r in Rall: P[r["f"]["party"],r["f"]["level"]][r["f"]["tkey"]].append(r)
MEAN=.34; MA={}
def run(norm,G,M0,a0,L=.3,W0=20,cap=120,learn=True,Glearn=None):
    """{(party, level): [(gather, log of the predicted over the recorded damage after the stand)]}; norm: a second's damage is divided by the haste and the cooldowns that ran in it"""
    out=collections.defaultdict(list)
    for k,g in P.items():
        cd=collections.defaultdict(float); cs=collections.defaultdict(float); M,a=M0,a0
        for i,t in enumerate(sorted(g)):
            rs=g[t]; MA[id(rs[0]['f'])]=(M,a); post=[r for r in rs if r["since"] is not None and r["since"]>=0]
            fac=lambda r:(1.3 if r["lust"] else 1)*(1+G*r["burst"]/3)/(1+G*MEAN)
            if len(post)>=10:
                p=sum(M*max(r["n"],1)**a*(1+L*r["lust"])*(1+G*r["burst"]/3)/(1+G*MEAN)*r["seed"] for r in post); q=sum(r["dmg"] for r in post); out[k].append((rs[0]["f"],math.log(p/max(q,1)),i>0))
            if not learn: continue
            for r in rs:
                if r["near"]>=.8*r["n"]:
                    n=min(24,round(r["n"])) or 1; cd[n]+=r["dmg"]/r["seed"]/(fac(r) if norm else 1); cs[n]+=1
                    if cs[n]>cap: cd[n]*=cap/cs[n]; cs[n]=cap
            pts=[(1,M0,W0),(8,M0*8**a0,W0)]+[(n,cd[n]/cs[n],cs[n]) for n in cs if cd[n]>0]
            sw=sum(w for *_,w in pts); sx=sum(w*math.log(n) for n,y,w in pts); sy=sum(w*math.log(y) for n,y,w in pts); sxx=sum(w*math.log(n)**2 for n,y,w in pts); sxy=sum(w*math.log(n)*math.log(y) for n,y,w in pts); det=sw*sxx-sx*sx
            if det>1e-9: a=min(1,max(.2,(sw*sxy-sx*sy)/det)); M=min(3,max(.2,math.exp((sy-(sw*sxy-sx*sy)/det*sx)/sw)))
    return out
def score(o,sel=lambda f:True):
    r=[]
    for h in(0,1):
        by=[ [abs(x) for f,x,l in v if l and sel(f)] for k,v in o.items() if v[0][0]["half"]==h]; by=[st.mean(b) for b in by if b]; r.append(round(st.mean(by),3))
    al=[x for v in o.values() for f,x,l in v if l and sel(f)]; return r,"bias %.2f"%math.exp(st.median(al)),len(al)
if __name__=="__main__":
    V={"as it is (haste and cooldowns taught to the curve)":(False,1.0,1.4,.6),"no learning":(False,1.0,1.4,.6,.3,20,120,False),"normalised":(True,1.0,1.4,.6),"normalised, cooldowns +50%":(True,.5,1.4,.6),"normalised, +50%, seed curve 2.0 n^.45":(True,.5,2.0,.45),"seed curve 2.0 n^.45, +50%, no learning":(True,.5,2.0,.45,.3,20,120,False)}
    for nm,a in V.items():
        o=run(*a); print(f"{nm:50s} all",*score(o),"| +24",*score(o,lambda f:f["level"]==24),"| +24, 8+ chosen",*score(o,lambda f:f["level"]==24 and f["d"]["chosen"]>=8),"| +24, under 8",*score(o,lambda f:f["level"]==24 and f["d"]["chosen"]<8))
