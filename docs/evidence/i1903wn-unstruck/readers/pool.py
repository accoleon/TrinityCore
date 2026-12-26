"""pool.py NEW.sqlite OLD.sqlite...: per play (first two gathers): swings of unstruck creatures at healer and dealers, damage of members on creatures before the tank, creatures turned on a member by a heal or a strike, with
p values (permutation of the plays, 20000 draws) of the new set against each old one and all together, and the ratio to the logs (a gather)."""
from contact import *
import random
def turned(K):
    c=sqlite3.connect(f"file:{os.environ['VF_WORK']}/{K['label'].split()[0]}.sqlite?mode=ro",uri=True);hi=end2(K);F,A=first(K);tk=tankof(K);M=K['members'];S=K['start'];H=heals(K)
    pn={i:g for g in M for i,(e,n) in K['unit'].items() if n==M[g][0]};last={};n=C.Counter();P=None
    for t,u,tg in c.execute('select t,unit,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(K['run'],K['instance'],S,S+hi*1000)):
        t=(t-S)/1000;v=pn.get(tg)
        if v and v!=tk and last.get(u)==tk and t<F.get(u,9e9) and K['unit'][u][0]: n[M[v][2]]+=1
        if v: last[u]=v
    return n
def play(K):
    o,hi=unstruck(K);F,A=first(K);tk=tankof(K);r=C.Counter()
    for x in o: r['swings '+x[1]]+=1;r['share '+x[1]]+=x[5]
    for u,by in A.items():
        if not K['unit'][u][0]: continue
        for g,(t,sp) in by.items():
            if g!=tk and 0<=t<=hi and t<F.get(u,9e9): r['first '+K['members'][g][2]]+=1
    if 'ev' in K:
        t=turned(K);r['turned healer']=t['healer'];r['turned dps']=t['dps']
    r['deaths']=sum(t<=hi for t,_ in K['dead']);return r
def perm(a,b):
    o=abs(sum(a)/len(a)-sum(b)/len(b));P=a+b;r=random.Random(1);n=0
    for _ in range(20000):
        r.shuffle(P);x=P[:len(a)];y=P[len(a):];n+=abs(sum(x)/len(x)-sum(y)/len(y))>=o-1e-12
    return n/20000
if __name__=='__main__':
    L=[play(K) for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
    S={pathlib.Path(f).stem:[play(K) for K in keys(f) if not(pathlib.Path(f).stem=='wm' and K['label'].split()[1][0] in 'rv')] for f in sys.argv[1:]}
    N=next(iter(S));old=[x for n,v in S.items() if n!=N for x in v]
    m=lambda v,k:sum(x[k] for x in v)/len(v)/2
    print('a gather'.ljust(18)+'logs'.rjust(8)+''.join(n.rjust(8) for n in S)+'  ratio of '+N+' to the logs | p against '+', '.join(list(S)[1:]+['all']))
    for k in('swings healer','swings dps','share healer','share dps','first healer','first dps','turned healer','turned dps','deaths'):
        a=[x[k] for x in S[N]];lg=m(L,k)
        print(k.ljust(18)+(f'{lg:8.2f}' if not k.startswith('turned') else '       -')+''.join(f'{m(v,k):8.2f}' for v in S.values())+(f'  {m(S[N],k)/lg:5.2f}' if lg else '      -')+' | '+', '.join(f'{perm(a,[x[k] for x in v]):.3f}' for v in [S[n] for n in list(S)[1:]]+[old] if v))
