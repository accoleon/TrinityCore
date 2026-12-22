from hazard import *
G=[('first',lambda f:f['d']['seq']==1 and f['set']!='ia'),('ia',lambda f:f['set']=='ia' and f['d']['seq']==1),('later <8',lambda f:f['d']['seq']>1 and len(met(f))<8),('later 8-11',lambda f:f['d']['seq']>1 and 8<=len(met(f))<12),('later 12+',lambda f:f['d']['seq']>1 and len(met(f))>=12),('later 2 Sp',lambda f:f['d']['seq']>1 and q3(f)>=2),('12+ +20',lambda f:f['d']['seq']>1 and len(met(f))>=12 and f['level']==20),('12+ +24',lambda f:f['d']['seq']>1 and len(met(f))>=12 and f['level']==24)]
I=[[k for k,(_,_,f) in enumerate(D_) if g(f)] for _,g in G]
for k in (.25,):
  for po,pt in ((2,2),(3,2),(3,3),(4,3),(4,4),(6,4)):
    X=feats(po,pt); A=np.array([[a[~h].sum(),a[h].sum(),b[~h].sum(),b[h].sum()] for a,b,h in X])
    def nll(v,i=slice(None)):
        H=np.exp(v[0])*(A[i,0]+k*A[i,1])+np.exp(v[1])*(A[i,2]+k*A[i,3]); p=np.clip(1-np.exp(-H),1e-9,1-1e-9); return -(Y[i]*np.log(p)+(1-Y[i])*np.log(1-p)).sum()
    r=min((minimize(nll,s,method='Nelder-Mead') for s in ([-2,-2],[0,0],[1,-1])),key=lambda r:r.fun); co,ct=np.exp(r.x)
    p=1-np.exp(-(co*(A[:,0]+k*A[:,1])+ct*(A[:,2]+k*A[:,3])))
    print(po,pt,f'LL -{r.fun:.1f} c {co:.3f} {ct:.3f}',' '.join(f'{l} {int(Y[i].sum())}/{p[i].sum():.1f}({len(i)})' for (l,_),i in zip(G,I)))
for f in F:
    if met(f) and f['d']['seq']>1 and len(met(f))>=12: print(f['set'],f['key'][2][-2:],f['level'],'chain',f['d']['chain'],'chosen',f['d']['chosen'],'beside',f['d']['beside'],'met',len(met(f)),'sp',q3(f),'%.2f'%chance(N,f),'died',died(f) and round(died(f)),f['o']['outcome'],'burst',round(f['d']['burst_ready'],1),'n deaths',len(f['deaths']))
