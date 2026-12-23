from lib import *
import pickle,json
D=pickle.load(open('/tmp/nx/no.pkl','rb'))
NM={55233:'VB',48792:'IBF',49028:'DRW',48743:'Pact',49039:'Lich',48707:'AMS'}; DUR={'VB':14,'IBF':8,'DRW':12,'Lich':13,'AMS':6}
def rep(k):
    v=D[k]; ev=[]
    for t,s in v['cs']:
        if s in NM and not any(n==NM[s] and t-x<4 for x,n in ev): ev.append((t,NM[s]))
    W=C.defaultdict(set)
    for d in v['dm']: W[int(d[0])].add(d[5])
    sec=[t for t in W]; L=C.Counter(); comb=C.Counter()
    cov={}
    for t in sec:
        a=frozenset(n for x,n in ev if n in DUR and x<=t<x+DUR[n]); L[len(a)]+=1; comb[a]+=1
    n=sum(L.values()); big={}
    print(k,{i:round(L[i]/n,2) for i in range(6)},'uptime',{q:round(sum(c for a,c in comb.items() if q in a)/n,2) for q in DUR},'both VB+DRW %.3f VB+IBF %.3f'%(sum(c for a,c in comb.items() if {'VB','DRW'}<=a)/n,sum(c for a,c in comb.items() if {'VB','IBF'}<=a)/n), 'casts/100s',{q:round(sum(1 for x,m in ev if m==q)*100/n,2) for q in NM.values()})
    return ev
e=rep('log 26968381'); print(' '.join(f'{round(t)}{n}' for t,n in e)); rep('log 22980036')
for k in D:
    if not k.startswith('log'): e=rep(k)
    if k.endswith('bc'): print(' '.join(f'{round(t)}{n}' for t,n in e))
