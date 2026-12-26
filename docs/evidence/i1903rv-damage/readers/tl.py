from mix import *
import sys
route,p,step=sys.argv[1],sys.argv[2],int(sys.argv[3]); hi=int(sys.argv[4]) if len(sys.argv)>4 else 620
Ps=ours(p,route)
nm={}
for P in Ps[:1]:
    for e,n in P.d.execute('select distinct entry,name from unit where entry>0'): nm[e]=n
def tab(ev):
    T=C.defaultdict(lambda:[0,set(),C.Counter(),C.defaultdict(set)])
    for t,s,a,g,*_ in ev:
        if 0<=t<hi:
            x=T[int(t//step)]; x[0]+=a; x[1].add(g); x[2][int(g.split(':')[-1] if g.split(':')[-1]!='None' else 0)]+=a; x[3][int(t)].add(g)
    return T
rt=tab(refev(route)); os_=[tab(ourev(P,hi)) for P in Ps]
print(route,'columns: second | M damage, mean targets a second, top entries;  log, then each key M/targets')
for i in range(hi//step):
    def f(x): return '%5.0f/%4.1f'%(x[0]/1e6,sum(map(len,x[3].values()))/step)
    print('%4d'%(i*step),f(rt[i]),'||',' '.join(f(o[i]) for o in os_),'|| log:',', '.join('%s %.0f'%(nm.get(e,e),a/1e6) for e,a in rt[i][2].most_common(3)),'|| ours:',', '.join('%s %.0f'%(nm.get(e,e),a/1e6) for e,a in os_[0][i][2].most_common(3)))
