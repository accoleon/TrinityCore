"""hazard.py: the form of a member's chance of dying a second, fitted to the recorded gathers over the creatures met: the loss share of the members other than the tank to a power, the tank's to a power, and a factor
while the party has the haste. A gather counts by whether a member died in it; its chance is taken over its projected fight. Half of the parties fit, the other half judge."""
from calib import *
import numpy as np, math
from scipy.optimize import minimize
FL=.5; LUST=40
def series(f):
    tr,names,mx=trace(N,f)
    if not tr: return None
    dr=max(1.0,f['d']['proj_draw_s']); o=[];t=[];h=[]
    for s,r in enumerate(tr):
        sh=[r[i][1]/max(r[i][0],FL*mx[i]) for i in range(len(names))]; ro=[f['role'][n] for n in names]
        o.append([x for x,q_ in zip(sh,ro) if q_!='t']); t.append([x for x,q_ in zip(sh,ro) if q_=='t'] or [0.0]); h.append(bool(f['d']['lust']) and dr<=s<dr+LUST)
    return np.array(o),np.array(t)[:,0],np.array(h)
D_=[]
for f in F:
    if not met(f) or f['d']['chain'] not in (12,21,11): continue
    x=series(f)
    if x is None or not len(x[0]): continue
    if any(r[0]<-m for r in []): continue
    D_.append((x,died(f) is not None,f))
P=sorted({(f['set'],)+f['key'] for _,_,f in D_}); half={p:i%2 for i,p in enumerate(P)}
def feats(po,pt): return [((x[0]**po).mean(axis=1),x[1]**pt,x[2]) for x,_,_ in D_]
Y=np.array([y for _,y,_ in D_],float); HF=np.array([half[(f['set'],)+f['key']] for _,_,f in D_])
def fit(po,pt,haste,idx):
    X=feats(po,pt)
    A=np.array([[a[~h].sum(),a[h].sum(),b[~h].sum(),b[h].sum()] for a,b,h in X])
    def nll(v,i=idx):
        co,ct=np.exp(v[0]),np.exp(v[1]); k=1/(1+np.exp(-v[2])) if haste else 1.0
        H=co*(A[i,0]+k*A[i,1])+ct*(A[i,2]+k*A[i,3]); p=np.clip(1-np.exp(-H),1e-9,1-1e-9); return -(Y[i]*np.log(p)+(1-Y[i])*np.log(1-p)).sum()
    best=min((minimize(nll,s,method='Nelder-Mead',options=dict(maxiter=4000)) for s in ([-3,-3,0],[-1,-3,-1],[-3,-1,0])),key=lambda r:r.fun)
    v=best.x; return best.fun,np.exp(v[0]),np.exp(v[1]),1/(1+np.exp(-v[2])) if haste else 1.0,lambda i:nll(v,i),A
if __name__=='__main__':
    al=np.arange(len(D_)); print(len(D_),'gathers',int(Y.sum()),'with a death')
    for haste in (False,True):
        for po in (1,1.5,2,2.5,3):
            for pt in (1,2,3):
                b=fit(po,pt,haste,al); hold=sum(fit(po,pt,haste,al[HF==h])[4](al[HF!=h]) for h in (0,1))
                print(f'haste {haste} others^{po} tank^{pt}: LL -{b[0]:.1f} held out -{hold:.1f}  c {b[1]:.4f} {b[2]:.4f} haste x{b[3]:.2f}')
