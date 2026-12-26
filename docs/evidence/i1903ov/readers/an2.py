# an2.py name=<pkl>...: signs before a press beside those of a random moment of the same fights, and which of two defensives goes first
import sys,pickle,bisect,random,collections as C
from defs import *
from an1 import med,tank
random.seed(3)
def signs(p,r,t,T,ec):
    # seconds since the member's damage began (a gap of 5 s ends a stand), an enemy cast that began in the 2 s before, healing of the healer in the 3 s before
    i=bisect.bisect_left(T,t); k=i
    while k>0 and T[k]-T[k-1]<5 if k<len(T) else False: k-=1
    into=t-T[k] if k<len(T) and T[k]<=t else 0
    hl=p['hT']; q=sum(x[1] for x in p['heal'][bisect.bisect_left(hl,t-3):bisect.bisect_left(hl,t)])/p['maxhp']*100
    return into,bisect.bisect_left(ec,t)-bisect.bisect_left(ec,t-2)>0,q
for a in sys.argv[1:]:
    n,f=a.split('='); R=pickle.load(open(f,'rb')); G=C.defaultdict(list); first=C.Counter(); pair=C.Counter()
    for r in R:
        ec=sorted(x[0] for x in r['ec'] if x[2] in('begincast','cast_begin','begin')) or sorted(x[0] for x in r['ec'])
        for p in r['P'].values():
            if not p['H'] or not p['maxhp']: continue
            T=[x[0] for x in p['H']]; p['hT']=[x[0] for x in p['heal']]; g='tank' if tank(p) else 'other'
            pr=[(t,s) for t,s in p['press'] if D[s][2]<1 and s not in(23920,110959,109304)]
            for t,s in pr:
                G[g,'press'].append(signs(p,r,t,T,ec)); G[g,'random'].append(signs(p,r,random.choice(T),T,ec))
            for (t,s),(u,v) in zip(pr,pr[1:]):
                if s!=v and u-t<=D[s][4]+2: pair[g,D[s][0],D[v][0],'overlap' if u-t<D[s][4]-1 else 'chain']+=1; first[g,'shorter recovery first' if D[s][6]<D[v][6] else 'longer first']+=1
    print('--',n)
    for k,v in sorted(G.items()): print(k,len(v),'| s into the stand %.0f, in its first 5 s %.0f%%, after 20 s %.0f%% | enemy cast began in the 2 s before %.0f%% | healer gave in 3 s %.0f%% of health, nothing %.0f%%'%(med([x[0] for x in v]),100*sum(x[0]<5 for x in v)/len(v),100*sum(x[0]>20 for x in v)/len(v),100*sum(x[1] for x in v)/len(v),sum(x[2] for x in v)/len(v),100*sum(x[2]<=0 for x in v)/len(v)))
    print(dict(first)); print(pair.most_common(10))
