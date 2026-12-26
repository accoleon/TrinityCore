"""shel.py SET...: the free dealers of whyaway.py by the order that held them away 2.5 s before Pulverize lands: an open shelter order, a pull chain order, a target order on another creature, none."""
import sys
from ev import *
from sec import at
from pair import pairs
import math
N=C.Counter()
for d in sys.argv[1:]:
    for S in base.keys(d):
        for w,ms,b,land,A in pairs(S):
            t=land-2.5;a=at(S,A,t);tb=C.defaultdict(list)
            for r in S['dealt']:
                if r[3]==246591 and w-1<=r[0]<=land+4: tb[r[2]].append(r[0])
            T=[u for u,v in tb.items() if v[-1]>t+.4 and at(S,u,t) and math.dist(at(S,u,t),a)<12] if a else []
            if not T: continue
            for g in S['members']:
                if g in(S['tank'],S['healer']) or any(r[1]==g and r[4]==1241464 and t-2.1<r[0]<t+2.1 for r in S['taken']): continue
                p=at(S,g,t)
                if not p or not 9<math.dist(p,a)<60: continue
                op={}
                for x in S['ev']:
                    if x[1]==g and x[3]=='order' and x[0]<=t:
                        q=x[4]
                        if q['state'] in('issued','accepted','fired'): op[q['order_id']]=(q['kind'],q.get('role'),q.get('target_entry'),round(x[0]-land,1),q.get('path_yd') and round(q['path_yd']),q.get('spell_name'),q.get('why'))
                        else: op.pop(q['order_id'],None)
                kinds={o[0] for o in op.values() if o[3]>-20}
                k='shelter' if 'shelter' in kinds else 'pull_chain' if 'pull_chain' in kinds else 'other'
                N[k]+=1;print(d+S['label'],round(land),S['members'][g][1],round(math.dist(p,a)),k,[o for o in op.values() if o[3]>-20 and o[0] in('shelter','target','pull_chain','place','soak')])
print(N)
