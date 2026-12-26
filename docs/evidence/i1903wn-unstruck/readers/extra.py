"""extra.py NEW OLD: end times with a permutation p (with and without the keys named after them), engagement of the last gather in those keys, swings at the healer by key."""
from pool import *
import statistics as s
N,O=[keys(f) for f in sys.argv[1:3]];drop=sys.argv[3:]
sh=lambda K:K['label'].split()[1]
print('swings at the healer by key',[(sh(K),[tuple(x)[:4] for x in unstruck(K)[0] if x[1]=='healer']) for K in N if any(x[1]=='healer' for x in unstruck(K)[0])])
a={sh(K):end2(K)-min(x[1] for x in K['combat']) for K in N};b=[end2(K)-min(x[1] for x in K['combat']) for K in O]
def pm(x,y):
    r=random.Random(1);o=abs(s.median(x)-s.median(y));P=x+y;n=0
    for _ in range(20000):
        r.shuffle(P);n+=abs(s.median(P[:len(x)])-s.median(P[len(x):]))>=o-1e-9
    return n/20000
for name,v in(('all',list(a.values())),('without '+' '.join(drop),[t for k,t in a.items() if k not in drop])): print(name,len(v),'median',round(s.median(v),1),'old',round(s.median(b),1),'p',pm(v,b))
for K in N:
    if sh(K) in drop+['vm']: print(sh(K),'end2',round(end2(K),1),[(K['unit'][u][1],K['unit'][u][0],round(x),y and round(y),z) for u,x,y,z in K['combat'] if x>80])
