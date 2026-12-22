"""What took the tank's health in the last 6 s before his first death, and his pool ticks and escape seconds from the stand's start."""
from common import *; import sys
for f in sys.argv[1:]:
    for s in ours(f):
        p=[q for q,v in s['who'].items() if v=='Brewmaster'][0]
        if not s['dead'][p]: print(s['name'],'tank lives'); continue
        D=s['dead'][p][0][0]; W=crowd(s)[2]; a=W[0][0] if W else D-20
        n=C.Counter();esc=0;o=None;tick=0
        for t,g,ty,x,y,d in s['raw']['rows']:
            if g!=p: continue
            if ty=='damage.taken' and D-6<t<=D+.1: n['%s %s'%(d.get('source'),d['spell'])]+=d.get('health_removed',0)
            if ty=='damage.taken' and a<=t<=D and d['spell']==1297701 and d.get('damage'): tick+=1
            if ty=='avoid.hazard' and a<=t<=D:
                if d.get('what')=='ground' and o is None: o=t
                elif d.get('what')=='clear' and o: esc+=t-o;o=None
        print(s['name'],'stand',a,'tank dead %.1f'%D,'escape s %.1f'%esc,'pool ticks',tick,{k:round(v/1e3) for k,v in n.most_common(6)})
