"""fit2.py: forms of the chance a second fitted by likelihood on every recorded gather but party run 6's, then counted on those: the tank's and the others' squared loss shares, the second moment of the creatures' bursts on the others (rate times burst over the pool squared), and what of the major and the group cooldowns is ready at the stand."""
import pickle, math, sys, numpy as np
from scipy.optimize import minimize
R=[r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/scratch-i1903in/proj/features.pkl','rb')) if r['joined'] and not r['boss']]
Y=np.array([r['died'] is not None for r in R]); SET=np.array([r['set'] for r in R]); S1=np.array([r['seq']==1 for r in R]); N=np.array([0 if r['n']<=8 else 1 if r['n']<=12 else 2 for r in R])
C=np.array([[r['burst'],sum(r['ready'][k] for k in('HTT','SLT','Rally'))/3] for r in R])
def run(use,out='r6',on=1,show=True):
    X=np.array([[r['x',on][0]+.25*r['x',on][1],r['x',on][2]+.25*r['x',on][3],r['bursts']*(.7 if r['lust'] else 1)] for r in R])*np.array(use[:3]); T=SET!=out; c=C*np.array(use[3:])
    H=lambda z:(X@np.exp(z[:3]))*np.exp(-(c@np.exp(z[3:])))
    def nll(z,M): h=np.maximum(H(z)[M],1e-9); y=Y[M]; return -(np.log(-np.expm1(-h[y])).sum()-h[~y].sum())
    def pen(z): return nll(z,T)+.02*((z[:3]-np.log([.1,.24,.05]))**2).sum()+.05*(z[3:]**2).sum()
    z=min((minimize(pen,[math.log(.1*k),math.log(.24*k),math.log(.05*j),-.5,-.5],method='Nelder-Mead',options=dict(maxiter=5000,maxfev=5000)) for k in(.3,1) for j in(.2,2)),key=lambda q:q.fun).x; P=1-np.exp(-H(z)); Q=~T
    def cl(M): return ' '.join(f"{'1-8 9-12 13+'.split()[k]} {P[M&(N==k)].sum():.1f}/{Y[M&(N==k)].sum()}" for k in range(3))
    print(f"terms {use} left out {out}: train nll {nll(z,T):.1f} test nll {nll(z,Q):.1f} | tank {np.exp(z[0]):.3f} others {np.exp(z[1]):.3f} bursts {np.exp(z[2]):.4f} major {np.exp(z[3]):.2f} group {np.exp(z[4]):.2f} | {out} first {P[Q&S1].sum():.1f}/{Y[Q&S1].sum()} later {cl(Q&~S1)} | fitted first {P[T&S1].sum():.1f}/{Y[T&S1].sum()} later {cl(T&~S1)}")
if __name__=='__main__':
    for on in (0,1):
        for u in ((1,1,0,0,0),(1,1,0,1,1),(1,0,1,1,1),(1,1,1,1,1)): print('enrage',on,end=' '); run(u,on=on)
    for out in ('r5','hx','ib','none'): run((1,1,0,1,1),out); run((1,1,0,1,0),out)
