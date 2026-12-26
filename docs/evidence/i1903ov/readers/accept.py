# accept.py name=<pkl>...: the acceptance lines: tanks, others, damage prevented a minute per specialization, Dark Pact a minute
import sys,pickle,bisect,collections as C
from defs import *
from an1 import med,tank
Z={}; names=[a.split('=')[0] for a in sys.argv[1:]]
for a in sys.argv[1:]:
    n,f=a.split('='); A=C.defaultdict(list); mins=C.Counter()
    for r in pickle.load(open(f,'rb')):
        for p in r['P'].values():
            if not p['H'] or not p['maxhp']: continue
            T=[x[0] for x in p['H']]; tot=sum(x[1] for x in p['H'])/T[-1]; grp='tanks' if tank(p) else 'others'
            for k in(grp,p['spec']): mins[k]+=T[-1]/60
            for t,s in p['press']:
                if D[s][2]>=1 or s in(23920,110959,109304): continue
                w=p['H'][bisect.bisect_left(T,t):bisect.bisect_left(T,t+D[s][4])]; am=sum(x[1] for x in w); j=bisect.bisect_left(p['hp'],(t,))-1
                x=(max((z[1] for z in w),default=0)/am if am else None,p['hp'][j][1] if j>=0 and t-p['hp'][j][0]<4 else None,am/D[s][4]/max(1,tot),am<=0,worth(s,p['H'],t,p['maxhp'])/p['maxhp']*100)
                for k in(grp,p['spec'],(p['spec'],D[s][0])): A[k].append(x)
    Z[n]=A,mins
for g in('tanks','others'):
    for n in names:
        v,m=Z[n][0][g],Z[n][1][g]
        print(f"{g:7} {n:8} presses {len(v):5} a minute {len(v)/m:.2f} | largest hit {med([x[0] for x in v if x[0] is not None]):.0%} | health at the press {med([x[1] for x in v if x[1] is not None]):.0f} | damage rate {med([x[2] for x in v]):.1f} | nothing under it {sum(x[3] for x in v)/len(v):.1%} | taken off a press {med([x[4] for x in v]):.1f}, a minute {sum(x[4] for x in v)/m:.1f}")
print('\ndamage taken off a minute by own defensives, % of maximum health'); print(f"{'':24}",*(f'{n:>10}' for n in names))
for sp in sorted({k for n in names[1:] for k in Z[n][0] if isinstance(k,str) and '-' in k}): print(f"{sp:24}",*(f"{sum(x[4] for x in Z[n][0][sp])/Z[n][1][sp]:10.1f}" if Z[n][1][sp] else f"{'-':>10}" for n in names))
print('\npresses a minute, taken off a press, nothing under it')
for k in sorted({k for n in names[1:] for k in Z[n][0] if isinstance(k,tuple)}):
    print(f"{k[0]+' '+k[1]:46}",' | '.join(f"{n} {len(Z[n][0][k])/Z[n][1][k[0]]:.2f} {med([x[4] for x in Z[n][0][k]]):5.1f} {sum(x[3] for x in Z[n][0][k])/len(Z[n][0][k]):4.0%}" if Z[n][0].get(k) else f"{n} none" for n in names))
