"""opening.py OURS.pkl...|LOG.pkl...: the first pull after Sentinel of Winter: when the big creature engaged first stands beside the pack, and what it cast on the way."""
import pickle,sys,bisect,math
from dmg import pulls
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb'))
    if not d['cr']: continue
    P=pulls(d)[:-1]
    if not P: continue
    s,e,xs=P[0]; w=[x for x in xs if x['entry']==245146 and x['life']]; p=[x for x in xs if x['name']=='Ruthless Totemcaller' and x['life']]
    if not w or not p: print(d['name'],'no pull of both'); continue
    w,p=w[0],p[0]
    def at(x,t):
        i=bisect.bisect_right([q[0] for q in x['life']],t)-1; return x['life'][max(i,0)]
    join=next((t/2 for t in range(0,120) if s+t/2>p['first'] and math.dist(at(w,s+t/2)[2:],at(p,s+t/2)[2:])<=8),None)
    def dps(a,b): return sum(q[4] for q in d['done'] if a<=q[0]<b)/1e6/(b-a)
    others=max(x['end'] for x in xs if x is not w and not (x['entry']==245148) and x['name']!='Grizzled Warbringer')
    print(f"{d['name']} +{d['level']}: pack engaged +{p['first']-s:.1f}, Warbringer within 8 yd of it +{join}, 30 M done by +{next((q for q in [t/2 for t in range(200)] if sum(z[4] for z in d['done'] if s<=z[0]<s+q)>30e6),None)}, others dead +{others-s:.0f} with Warbringer at {100*at(w,others)[1]/w['maxhp']:.0f}%, its death +{w['end']-s:.0f}; M/s to others' death {dps(s,others):.2f}, after {dps(others,w['end']) if w['end']-others>1 else 0:.2f}")
    if d['side']=='ours':
        for t,m,ff,y,q in d['rows']+[(a,'-',b,c,g) for a,b,c,g in d['inst_rows']]:
            pass
