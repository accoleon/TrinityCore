"""hazard2.py: with both losses squared, the constants at a fixed factor for the haste, and expected against seen deaths by group."""
from hazard import *
X=feats(2,2); A=np.array([[a[~h].sum(),a[h].sum(),b[~h].sum(),b[h].sum()] for a,b,h in X])
def cal(p,name):
    G=[('first gathers, route pick',lambda f:f['d']['seq']==1 and f['set']!='ia'),('17 taken whole (ia)',lambda f:f['set']=='ia' and f['d']['seq']==1),('later, met under 8',lambda f:f['d']['seq']>1 and len(met(f))<8),('later, met 8-11',lambda f:f['d']['seq']>1 and 8<=len(met(f))<12),('later, met 12+',lambda f:f['d']['seq']>1 and len(met(f))>=12),('later, 0 or 1 Spirit',lambda f:f['d']['seq']>1 and q3(f)<2),('later, 2 Spirits',lambda f:f['d']['seq']>1 and q3(f)>=2),('+20',lambda f:f['level']==20),('+24',lambda f:f['level']==24)]
    print(name); 
    for l,g in G:
        i=[k for k,(_,_,f) in enumerate(D_) if g(f)]; print(f'   {l:28} n {len(i):3} deaths {int(Y[i].sum()):2} expected {p[i].sum():5.1f}')
    for lo,hi in ((0,.05),(.05,.1),(.1,.15),(.15,.2),(.2,.25),(.25,.35),(.35,.5),(.5,1.1)):
        i=(p>=lo)&(p<hi); print(f'   chance {lo:.2f}-{hi:.2f}: {int(Y[i].sum())} of {int(i.sum())}, expected {p[i].sum():.1f}')
cal(np.array([chance(N,f) for _,_,f in D_]),'the build before')
for k in (0,.1,.25,.5,1):
    def nll(v,i=slice(None)):
        H=np.exp(v[0])*(A[i,0]+k*A[i,1])+np.exp(v[1])*(A[i,2]+k*A[i,3]); p=np.clip(1-np.exp(-H),1e-9,1-1e-9); return -(Y[i]*np.log(p)+(1-Y[i])*np.log(1-p)).sum()
    r=minimize(nll,[-2,-2],method='Nelder-Mead'); hold=sum(nll(minimize(lambda v:nll(v,HF==h),[-2,-2],method='Nelder-Mead').x,HF!=h) for h in (0,1)); co,ct=np.exp(r.x)
    print(f'haste x{k}: LL -{r.fun:.1f} held out -{hold:.1f} others {co:.3f} tank {ct:.3f}')
    if k in (.25,.5): cal(1-np.exp(-(co*(A[:,0]+k*A[:,1])+ct*(A[:,2]+k*A[:,3]))),f'squared, haste x{k}')
