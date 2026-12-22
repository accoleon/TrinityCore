"""simplan.py FILES: PlanFight's Barkskin placement walked over each recorded pull (boss health as recorded, first use at the first bellow), for ways to place it: bursts reached and covered, by number. leak: the own row spends it 1 s after bellows 4 and 6 (as recorded)."""
import pickle,sys,bisect,collections as C
P=[p for f in sys.argv[1:] for p in pickle.load(open(f,'rb')) if p['dur']>200]
CD=60
def run(p,mode,margin=0,leak=False):
    b=sorted(p['boss']);mx=max(h for _,h in b);T=[x for x,_ in b];sup=[32.0+40.1*i for i in range(12)];
    # recorded bursts shift the rest
    for i in range(12):
        t=[e[0] for e in p['taken'] if e[2]==1234734 and sup[i]-6<e[0]<sup[i]+14]
        if t: 
            d=min(t)-sup[i]; sup=[s if j<i else s+d for j,s in enumerate(sup)]
    ready=68.;use=[];t=10.
    while t<p['dur']:
        i=bisect.bisect(T,t)-1;h=b[i][1] if i>=0 else mx;est=t+(h/((mx-h)/t) if mx>h else 200)
        W=[s for s in sup if s>t and s+4.5<=est+margin]
        if mode=='back':
            U=[]
            for w in reversed(W):
                if all(abs(w-u)>=CD for u in U) and ready<=w-.5: U.append(w)
        else:
            U=[]
            for w in W:
                if all(abs(w-u)>=CD for u in U) and ready<=w-.5: U.append(w)
        nx=min(U,default=None)
        if nx and nx-t<=1.5 and ready<=t: use.append(nx);ready=t+CD
        elif ready<=t:
            bl=[x for x in p['bel'] if 0<x-t<=1.5] or ([x for x in p['bel'] if .5<t-x<=1.0 and round((x-9)/40.1)+1 in(4,6)] if leak else [])
            if bl and (leak and bl[0]<t or not (nx and t+CD>nx)): use.append(-bl[0]);ready=t+CD
        t+=.25
    return [s for s in sup if s<p['dur']],use
for mode,m,l in(('back',0,True),('back',0,False),('back',8,False),('back',15,False),('fwd',0,False),('fwd',15,False),('back',-10,False)):
    R=C.Counter();K=C.Counter();B=0
    for p in P:
        s,u=run(p,mode,m,l)
        for i,x in enumerate(s): R[i+1]+=1;K[i+1]+=x in u
        B+=sum(x<0 for x in u)
    print(mode,m,'leak' if l else '', ' '.join(f"b{i}:{K[i]}/{R[i]}" for i in sorted(R)),'bursts',sum(K.values()),'bellows',B)
print('--- weighted: a burst past the estimated end counts by its chance, ties to the later')
def dp(W,ready,g):
    best=[(0,())]*(len(W)+1);S=[None]*len(W)
    def f(i,last):
        if i==len(W): return (0,0,())
        r=f(i+1,last)
        w,pr,k=W[i]
        if ready<=w-.5 and (last is None or w-last>=CD):
            v,l,u=f(i+1,w);c=(v+pr*(1+g*k),l+w*1e-6,(w,)+u)
            if c[0]+c[1]>r[0]+r[1]: r=c
        return r
    return f(0,None)[2]
def run2(p,r0,frac,g):
    b=sorted(p['boss']);mx=max(h for _,h in b);T=[x for x,_ in b];sup=[32.0+40.1*i for i in range(12)]
    for i in range(12):
        t=[e[0] for e in p['taken'] if e[2]==1234734 and sup[i]-6<e[0]<sup[i]+14]
        if t: d=min(t)-sup[i]; sup=[s if j<i else s+d for j,s in enumerate(sup)]
    ready=r0;use=[];t=10.
    while t<p['dur']:
        i=bisect.bisect(T,t)-1;h=b[i][1] if i>=0 else mx;left=h/((mx-h)/t) if mx>h else 200
        W=[]
        for k,s in enumerate(sup):
            if s<=t: continue
            over=(s+4.5-t)-left;pr=1 if over<=0 else 1-over/(frac*left) if frac else 0
            if pr>0: W.append((s,pr,k))
        U=dp(W,max(ready,0),g) if W else ()
        nx=min(U,default=None)
        if nx and nx-t<=1.5 and ready<=t: use.append(nx);ready=t+CD
        elif ready<=t:
            bl=[x for x in p['bel'] if 0<x-t<=1.5]
            if bl and not (nx and t+CD>nx): use.append(-bl[0]);ready=t+CD
        t+=.5
    return [s for s in sup if s<p['dur']],use
for r0 in(68,10):
  for frac,g in((0,0),(.15,0),(.25,0),(.4,0),(.25,.1),(.25,.2),(.4,.2)):
    R=C.Counter();K=C.Counter();B=0
    for p in P:
        s,u=run2(p,r0,frac,g)
        for i,x in enumerate(s): R[i+1]+=1;K[i+1]+=x in u
        B+=sum(x<0 for x in u)
    print('ready from',r0,'chance falls over',frac,'later weighs',g,' '.join(f"b{i}:{K[i]}/{R[i]}" for i in sorted(R)),'bursts',sum(K.values()),'bellows',B)
