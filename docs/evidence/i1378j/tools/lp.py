# amounts (of 100) that fit the crystal's state after every event: L1 slack, then each amount's range at the least slack + tol
import sys,numpy as np; sys.path.insert(0,'/tmp/i1378j-w/tools')
from fit import seq
from scipy.optimize import linprog
import os
CUT=set('irVzMHt9Olc vq0TmMReW-k Syn_wsGuUqw vxPiVeuNlcI lFMV6rMXPRY 5oMf8uCyXhY IKIC0psF6GU WPXRBw94VYk'.split())
K=list('TRAPWC')
def rows(vs):
    r=[]
    for v in vs:
        ev,st,rev=seq(v); c=np.zeros(6)
        if not rev or not ev: continue
        for (t,k,s),z in zip(ev,st):
            if k not in K: print('unknown',v,t,k); break
            c[K.index(k)]+=1
            if z>0: r.append((-c.copy(),-z*100/3,v,t))
            if z<3: r.append((c.copy(),(z+1)*100/3,v,t))
    return r
def fit(r,verbose=1,wh=1.0):
    n=len(r); A=np.zeros((n,6+n)); b=np.zeros(n)
    for i,(c,h,v,t) in enumerate(r): A[i,:6]=c; A[i,6+i]=-1; b[i]=h
    bd=[(1,60)]*6+[(0,None)]*n; cost=np.r_[np.zeros(6),np.array([wh if x[1]>0 else 1.0 for x in r])]
    s=linprog(cost,A,b,bounds=bd,method='highs'); best=s.fun
    out={}
    for tol in (0.5,5):
        A2=np.vstack([A,cost]); b2=np.r_[b,best+tol]; R={}
        for j,k in enumerate(K):
            e=np.zeros(6+n); e[j]=1
            R[k]=(round(linprog(e,A2,b2,bounds=bd,method='highs').fun,1),round(-linprog(-e,A2,b2,bounds=bd,method='highs').fun,1))
        out[tol]=R
    if verbose:
        print('hunts',len({x[2] for x in r}),'constraints',n,'slack',round(best,1),'best',dict(zip(K,s.x[:6].round(1))))
        for t,R in out.items(): print('  slack +',t,R)
        for i,(c,h,v,t) in enumerate(r):
            if s.x[6+i]>.05: print('   miss',round(s.x[6+i],1),v,t,'too low' if h<0 else 'too high',dict(zip(K,abs(c).astype(int))),'bound',round(abs(h),1))
    return best,s.x[:6],out
if __name__=='__main__':
    al=[a for a in open('/tmp/i1378j-w/normal.txt').read().split() if a not in CUT and os.path.exists(f'/tmp/i1378j-w/lab/{a}.json')]
    for wh in (1.0,5.0):
        b,x,o=fit(rows(al),0,wh); print('all',len(al),'weight',wh,'slack',round(b),dict(zip(K,[float(q) for q in x.round(1)])),'range',{k:v for k,v in o[5].items()})
    res={}
    for a in al:
        r=rows([a])
        if r: res[a]=sum(max(0,(1 if h>0 else 1)*(float(c@x)-h)) if h>0 else 0 for c,h,_,_ in r),sum(max(0,float(c@x)-h) for c,h,_,_ in r if h<0)
    print('per hunt (too high, too low) at weight 5:',' '.join(f"{k[:5]}:{a:.0f}/{b:.0f}" for k,(a,b) in res.items()))
