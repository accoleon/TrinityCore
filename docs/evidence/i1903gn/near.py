"""For each cast of a spec's builders and finishers: enemies alive within 8 yd of the cast's target (or of the caster without one)."""
import pickle,sys,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903gn/tree/docs/evidence/i1903gn')
from prio_ref import hp_at
R=pickle.load(open(sys.argv[1],'rb')); spec=sys.argv[2]; names=sys.argv[3].split(',')
T=C.defaultdict(C.Counter); runs=[]
for x,r in R.items():
    P=[p for p,i in r['players'].items() if i['spec'].endswith(spec)]
    if not P: continue
    runs.append((x,r['level']))
    cr=list(r['creatures'].values())
    for t,p,a,n,k,cx,cy in r['casts']:
        if p not in P or n not in names: continue
        liv=[c for c in cr if c['first']-.5<=t<=(c['dead'] or c['last'])]
        if k in r['creatures']: h=hp_at(r['creatures'][k],t); X,Y=h[2],h[3]
        else: X,Y=cx,cy
        m=sum(1 for c in liv if ((hp_at(c,t)[2]-X)**2+(hp_at(c,t)[3]-Y)**2)**.5<=9.5)
        T[min(m,12)][n]+=1
print(runs)
for m in sorted(T): 
    z=sum(T[m].values()); print('%2d enemies n %4d'%(m,z),'  '.join('%s %2.0f%%'%(n,100*T[m][n]/z) for n in names))
