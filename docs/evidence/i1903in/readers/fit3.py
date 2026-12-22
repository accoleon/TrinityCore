"""fit3.py: the chance a second with what is ready counted only from the stand for WINDOW seconds (fit2.py: over the whole fight), fitted with and without the first wave's eight first gathers; the others' loss from the draw on counts in full."""
import pickle, math, numpy as np
from scipy.optimize import minimize
R=[r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/scratch-i1903in/proj/features.pkl','rb')) if r['joined'] and not r['boss']]
Y=np.array([r['died'] is not None for r in R]); SET=np.array([r['set'] for r in R]); S1=np.array([r['seq']==1 for r in R]); N=np.array([0 if r['n']<=8 else 1 if r['n']<=12 else 2 for r in R])
C=np.array([[r['burst'],sum(r['ready'][k] for k in('HTT','SLT','Rally'))/3] for r in R])
def feats(r,lo,hi):
    o=np.zeros(4)   # tank in, others in, tank out, others out of the window
    for h,s,a,b in r['v',1]:
        w=.25 if h else 1.; i=0 if lo<=s<hi else 2; o[i]+=w*a*a; o[i+1]+=w*sum(v*v for v in b)/max(1,len(b))
    return o
def run(lo,hi,out,lam=.02):
    X=np.array([feats(r,lo,hi) for r in R]); T=~np.isin(SET,out)
    H=lambda z:(X[:,0]*math.exp(z[0])+X[:,1]*math.exp(z[1]))*np.exp(-(C@np.exp(z[2:4])))+X[:,2]*math.exp(z[0])+X[:,3]*math.exp(z[1])
    def nll(z,M): h=np.maximum(H(z)[M],1e-9); y=Y[M]; return -(np.log(-np.expm1(-h[y])).sum()-h[~y].sum())
    pen=lambda z:nll(z,T)+lam*((z[:2]-np.log([.3,.24]))**2).sum()+.05*(z[2:]**2).sum()
    z=min((minimize(pen,[math.log(.3*k),math.log(.24*k),g,g],method='Nelder-Mead',options=dict(maxiter=5000,maxfev=5000)) for k in(.4,1.5) for g in(-.7,.5)),key=lambda q:q.fun).x; P=1-np.exp(-H(z))
    cl=lambda M:' '.join(f"{'1-8 9-12 13+'.split()[k]} {P[M&(N==k)].sum():.1f}/{Y[M&(N==k)].sum()}" for k in range(3))
    print(f"window {lo}..{hi} left out {out}: nll {nll(z,T):.1f} | tank {math.exp(z[0]):.3f} others {math.exp(z[1]):.3f} major {math.exp(z[2]):.2f} group {math.exp(z[3]):.2f} | r6 first {P[(SET=='r6')&S1].sum():.1f}/0 later {cl((SET=='r6')&~S1)} | w1 first {cl((SET=='w1')&S1)} later {cl((SET=='w1')&~S1)} | others first {cl(~np.isin(SET,['r6','w1'])&S1)} later {cl(~np.isin(SET,['r6','w1'])&~S1)}")
if __name__=='__main__':
    for lo,hi in ((-99,999),(0,999),(0,90),(0,60),(0,45),(0,30)): run(lo,hi,['r6','w1']); run(lo,hi,['r6'])
