from secs import *
import numpy as np
from scipy.optimize import minimize
F=load(); R=[r for r in table(F) if r["n"]>=1 and r["seed"]>0 and r["since"] is not None and r["since"]>=0]
def arr(R): return (np.array([max(1,r["n"]) for r in R]),np.array([r["dmg"]/r["seed"] for r in R]),np.array([r["lust"] for r in R],float),np.array([r["burst"]/3 for r in R]))
def fit(R,fix={}):
    """quasi-Poisson: the fitted sums equal the recorded ones; every party weighs the same"""
    n,y,lu,b=arr(R); c=collections.Counter(r["f"]["party"] for r in R); w=np.array([1/c[r["f"]["party"]]**.5 for r in R])
    nm=("M","a","L","G"); free=[k for k in nm if k not in fix]
    def full(p): d=dict(fix); d.update(zip(free,p)); return d
    def dev(p):
        d=full(p); m=np.exp(d["M"])*n**d["a"]*(1+max(d["L"],0)*lu)*(1+max(d["G"],0)*b); return float((w*(m-y*np.log(m))).sum())
    q=minimize(dev,[dict(M=.6,a=.5,L=.3,G=.5)[k] for k in free],method="Nelder-Mead",options=dict(maxiter=4000,xatol=1e-4,fatol=1e-4)); d=full(q.x); d["M"]=float(np.exp(d["M"])); return d
def ev(R,d):
    n,y,lu,b=arr(R); m=d["M"]*n**d["a"]*(1+d["L"]*lu)*(1+d["G"]*b); return m.sum()/y.sum()
rule=dict(M=1.4/1.34,a=.6,L=.3,G=1.0)
if __name__=="__main__":
    print("mean share of the cooldowns running",round(st.mean(r["burst"]/3 for r in R),3),"without the first 20 s",round(st.mean(r["burst"]/3 for r in R if r["since"]>=20),3))
    for lv in (None,20,24):
        X=[r for r in R if lv in(None,r["f"]["level"])]; d=[fit([r for r in X if r["f"]["half"]==h]) for h in(0,1)]
        for h in(0,1):
            o=[r for r in X if r["f"]["half"]!=h]; z=collections.defaultdict(list); [z[r["f"]["party"]].append(r) for r in o]
            print("level",lv,"fit on half",h,{k:round(v,2) for k,v in d[h].items()},"| other half: fit/recorded",round(ev(o,d[h]),2),"rule",round(ev(o,rule),2),"| party error, mean |log|: fit",round(st.mean(abs(math.log(ev(v,d[h]))) for v in z.values() if len(v)>20),2),"rule",round(st.mean(abs(math.log(ev(v,rule))) for v in z.values() if len(v)>20),2))
    d=fit(R); print("all",{k:round(v,2) for k,v in d.items()})
    lab=((1,3),(3,5),(5,8),(8,12),(12,16),(16,99))
    for a,b in lab:
        X=[r for r in R if a<=r["n"]<b]
        print(f"  {a}-{b-1} creatures, {len(X)} s, {len({r['f']['party'] for r in X})} parties: rule/recorded {ev(X,rule):.2f}, fit of the other half/recorded",[round(ev([r for r in X if r['f']['half']!=h],fit([r for r in R if r['f']['half']==h])),2) for h in(0,1)])
