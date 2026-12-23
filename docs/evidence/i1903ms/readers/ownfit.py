"""ownfit.py: the own healing of a tank on what its creatures rows give and on the damage of the party, windows of 20 s."""
import replay as R, ownheal as O
def rows(pred,step=20):
    out=[]
    for f in R.F:
        if not pred(f) or f['boss']: continue
        n=int(min([d[0] for d in f['deaths'] if d[1]=='t']+[len(f['t_raw'])])); k=R.mult(f['level'])/R.mult(24)
        for a in range(0,n-step+1,step):
            s=lambda q:sum(f[q][a:a+step])/step
            rt=sum(R.SEED[l[2]][0]*k for l in f['life'].values() if l[2] in R.SEED for i in range(a,a+step) if l[0]<=i<=l[1])/step
            if rt>3e4: out.append((s('t_own_heal'),rt,s('dmg')))
    return out
for n,p in (('kt',lambda f:f['src']=='kt'),('mj',lambda f:f['src']=='mj' and f['spec']=='Blood'),('mj24',lambda f:f['src']=='mj' and f['spec']=='Blood' and f['level']==24),('log',lambda f:f['src']=='ref' and f['spec']=='Blood' and R.clean(f)),('kt+mj',lambda f:f['src'] in('kt','mj') and f['spec']=='Blood'),('all',lambda f:(f['src'] in('kt','mj') or f['src']=='ref' and R.clean(f)) and f['spec']=='Blood'),('brew',lambda f:f['src']!='ref' and f['spec']=='Brewmaster')):
    r=rows(p); y=[x[0] for x in r]; X=[[x[1],x[2]] for x in r]; c=O.lsq(X,y); m=sum(y)/len(y); print(n,len(r),'rows %.2f dmg %.3f'%tuple(c),'fixed .052: %.2f'%(sum(a-.052*x[1] for a,x in zip(y,X))/sum(x[0] for x in X)),'R2 %.2f'%(1-sum((v-sum(p*q for p,q in zip(c,x)))**2 for v,x in zip(y,X))/sum((v-m)**2 for v in y)))
