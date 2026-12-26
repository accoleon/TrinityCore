"""check.py SET...: fights of the ridge pack in the named archives beside the 36 of the whole keys and the logs."""
import sys
from ev import *
from math import comb
L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS]
B=[(f"{d}-{S['label']}",S) for d in('ul','uj','uq') for S in base.keys(d)]
N=[(f"{d}-{S['label']}",S) for d in sys.argv[1:] for S in base.keys(d)]
def has(S): return any(r[3]==241869 and r[0]>=S['from']-1 for r in S['dealt'])
def row(X):
    T=C.defaultdict(list)
    for n,S in X:
        if not has(S): T['none'].append(n);continue
        lo,hi,end=fight(S);w=[x for x in waves(S) if lo-2<=x[0]<=hi+12];k=S['tank']
        T['avatar life'].append(hi-lo);T['pack s'].append(end-lo)
        ln=[m[1]-m[0] for _,ms in w for g,m in ms.items()];T['len']+=ln
        T['ticks']+=[m[2] for _,ms in w for m in ms.values()]
        T['tombs'].append(len(ln));T['off'].append(sum(r[4]==1240280 and r[1]!=k and lo-2<=r[0]<=hi+5 for r in S['taken']))
        T['offdmg'].append(sum((r[5]+(r[6] or 0)) for r in S['taken'] if r[4]==1240280 and r[1]!=k and lo-2<=r[0]<=hi+5)/1e6)
        for nm,sp in(('ward',1296519),('cryo',1239871),('tomb hits',1241464)): T[nm].append(sum(r[4]==sp and lo-8<=r[0]<=end for r in S['taken']))
        d=sorted((round(t,1),S['members'][g][1]) for t,g in S['dead'] if lo-8<=t<=end+3);T['deaths'].append(len(d))
        if d: T['who'].append((n,d))
        T['wipe'].append(len({x[1] for x in d})>=5)
        T['killed'].append(any(q[0] and q[3]=='killed' and S['unit'].get(q[0],(0,))[0]==241869 and q[2] and q[2]>=lo for q in S.get('combat',[])) if 'combat' in S else True)
    return T
R={}
for nm,X in(('logs',L),('logs +20 to +22',[x for x in L if int(x[0][-2:])<=22]),('before',B),('i1903ul',[x for x in B if x[0].startswith('ul')]),('wave',N),*((r,[x for x in N if ('blood' in x[1]['route'])==(r=='wave, blood')]) for r in('wave, blood','wave, log-22980036'))):
    T=R[nm]=row(X);n=len(T['deaths'])
    if not n: print(nm,'none');continue
    f=lambda k:f"{st.median(T[k]):.1f}/{st.mean(T[k]):.2f}"
    print(nm,'fights',n,'without the Avatar',T['none'],'| deaths',sum(T['deaths']),'in',sum(x>0 for x in T['deaths']),'fights, wipes',sum(T['wipe']),'Avatar killed',sum(T['killed']))
    print('   median/mean:',{k:f(k) for k in('avatar life','pack s','tombs','len','ticks','off','offdmg','ward','cryo','tomb hits')})
    print('   ',T['who'])
def fisher(a,n,b,m):
    k=a+b;p=lambda x:comb(n,x)*comb(m,k-x)/comb(n+m,k);return sum(p(x) for x in range(0,a+1) if k-x<=m)
if R['wave']['deaths']:
    w,b=R['wave']['deaths'],R['before']['deaths'];a,c=sum(x>0 for x in w),sum(x>0 for x in b)
    print('fights with a death',a,len(w),'before',c,len(b),'one-sided Fisher p %.3f'%fisher(a,len(w),c,len(b)))
    r=len(w)/(len(w)+len(b));k=sum(w)+sum(b);print('deaths',sum(w),'before',sum(b),'conditional binomial p %.3f'%sum(comb(k,i)*r**i*(1-r)**(k-i) for i in range(sum(w)+1)))
