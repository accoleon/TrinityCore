from common import *
import math
T=collections.defaultdict(list)
for P in parties():
    b=P.ev("feature='dispel' and type='applied' and json_extract(payload,'$.aura')=1239860"); e={(q[5]['app']):q for q in P.ev("feature='dispel' and type='ended' and json_extract(payload,'$.aura')=1239860")}
    c={}
    for q in P.ev("feature='dispel' and type='cast' and json_extract(payload,'$.aura')=1239860"): c.setdefault(q[5]['app'],[]).append((q[5]['since_applied_ms'],q[5]['result']))
    h=P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1239871")
    kill=P.ev("feature='dispel' and type='ended'")
    for q in b:
        a=q[5]['app']; en=e.get(a)
        if not en or en[0]<q[0]: continue
        age=en[5]['age_ms']
        # hits per tick group within life
        w=[x for x in h if q[0]-300<=x[0]<=q[0]+age+300]
        others=P.ev("feature='dispel' and type='applied'",q[0]-8500,q[0])
        busy=[r for r in P.ev("feature='dispel' and type='cast' and json_extract(payload,'$.result')='removed'",q[0]-8000,q[0]+age) if r[5]['app']!=a]
        live=sum(1 for z in b if z[0]<=q[0] and e.get(z[5]['app']) and e[z[5]['app']][0]>q[0])
        T[P.set].append((age/1000,len(w),en[5]['why'],P.names.get(q[5]['target_guid'],'?')[:4],len(busy),[ (r[5].get('spell'),r[5]['aura']) for r in busy][:3],P.suf,round((q[0]-P.o)/1000),live))
for s,v in T.items():
    v.sort(); a=[x[0] for x in v]
    print(s,len(v),'age median %.1f p75 %.1f p90 %.1f'%(statistics.median(a),a[int(.75*len(a))],a[int(.9*len(a))]),'hits by age: <1.5s %.1f, 1.5-4 %.1f, >4 %.1f'%tuple(statistics.mean([x[1] for x in v if lo<=x[0]<hi] or [0]) for lo,hi in((0,1.5),(1.5,4),(4,99))),'count',[sum(1 for x in v if lo<=x[0]<hi) for lo,hi in((0,1.5),(1.5,4),(4,99))])
    for x in [x for x in v if x[0]>3]: print('   ',x)
