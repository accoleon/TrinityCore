"""burst.py: the members' chance of dying with what the creatures' bursts add: the mean over time of the loss share to a power, when each creature deals its damage in bursts of its measured spike."""
from calib import *
import numpy as np, math
from scipy.optimize import minimize
FL=.5; LUST=40; B=BURSTS(); CH=(12,21,11,51,61)
D_=[]
for f in F:
    if not met(f) or f['d']['chain'] not in CH: continue
    tr,names,mx=moments(B,f)
    if not tr: continue
    dr=max(1.0,f['d']['proj_draw_s']); ro=[f['role'][n] for n in names]; oi=[i for i,r in enumerate(ro) if r!='t']; ti=[i for i,r in enumerate(ro) if r=='t']
    a=np.array(tr); pool=np.maximum(a[:,:,0],FL*np.array(mx)[None,:]); L1=a[:,:,1]/pool; V=a[:,:,2]/pool**2; K=a[:,:,3]/pool**3
    h=np.array([bool(f['d']['lust']) and dr<=s<dr+LUST for s in range(len(tr))])
    D_.append((dict(m1=L1[:,oi].mean(1),m2=(L1**2)[:,oi].mean(1),m3=(L1**3)[:,oi].mean(1),b2=(L1**2+V)[:,oi].mean(1),b3=(L1**3+3*L1*V+K)[:,oi].mean(1),v=V[:,oi].mean(1),t2=(L1**2)[:,ti].sum(1),t3=(L1**3)[:,ti].sum(1)),h,died(f) is not None,f))
Y=np.array([y for _,_,y,_ in D_],float); P=sorted({(x[3]['set'],)+x[3]['key'] for x in D_}); half={p:i%2 for i,p in enumerate(P)}; HF=np.array([half[(x[3]['set'],)+x[3]['key']] for x in D_])
N12=lambda f:len(met(f))>=12
G=[('first',lambda f:f['d']['seq']==1 and f['set']!='ia'),('17 whole',lambda f:f['set']=='ia' and f['d']['seq']==1),('later <8',lambda f:f['d']['seq']>1 and len(met(f))<8),('8-11 0-1Sp',lambda f:f['d']['seq']>1 and 8<=len(met(f))<12 and q3(f)<2),('8-11 2Sp',lambda f:f['d']['seq']>1 and 8<=len(met(f))<12 and q3(f)>1),('12+ 0Sp',lambda f:f['d']['seq']>1 and N12(f) and q3(f)==0),('12+ 1Sp',lambda f:f['d']['seq']>1 and N12(f) and q3(f)==1),('12+ 2Sp',lambda f:f['d']['seq']>1 and N12(f) and q3(f)>1)]
I=[[k for k,x in enumerate(D_) if g(x[3])] for _,g in G]
def run(o,t,k):
    A=np.array([[x[0][o][~x[1]].sum(),x[0][o][x[1]].sum(),x[0][t][~x[1]].sum(),x[0][t][x[1]].sum()] for x in D_]); s=A[:,:2].sum()/len(A); u=A[:,2:].sum()/len(A)
    def nll(v,i=slice(None)):
        H=np.exp(v[0])/s*(A[i,0]+k*A[i,1])+np.exp(v[1])/u*(A[i,2]+k*A[i,3]); p=np.clip(1-np.exp(-H),1e-9,1-1e-9); return -(Y[i]*np.log(p)+(1-Y[i])*np.log(1-p)).sum()
    go=lambda i:min((minimize(nll,s0,args=(i,),method='Nelder-Mead') for s0 in ([-1,-2],[-2,-1],[-1,-9])),key=lambda r:r.fun)
    r=go(slice(None)); hold=sum(nll(go(HF==h).x,HF!=h) for h in (0,1)); co,ct=np.exp(r.x[0])/s,np.exp(r.x[1])/u
    p=1-np.exp(-(co*(A[:,0]+k*A[:,1])+ct*(A[:,2]+k*A[:,3]))); return r.fun,hold,co,ct,p
if __name__=='__main__':
    print(len(D_),int(Y.sum())); p0=np.array([chance(N,x[3]) for x in D_]); print('before',' '.join(f'{l} {int(Y[i].sum())}/{p0[i].sum():.1f}({len(i)})' for (l,_),i in zip(G,I)))
    for k in (.25,1):
        for o,t in (('m1','t2'),('m2','t2'),('m3','t2'),('v','t2'),('b2','t2'),('b2','t3'),('b3','t2'),('b3','t3')):
            f,h,co,ct,p=run(o,t,k); print(f'haste x{k} {o} {t}: LL -{f:.1f} held out -{h:.1f} c {co:.4f} {ct:.3f} |',' '.join(f'{l} {int(Y[i].sum())}/{p[i].sum():.1f}' for (l,_),i in zip(G,I)))
