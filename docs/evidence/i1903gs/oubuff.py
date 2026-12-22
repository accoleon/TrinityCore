"""Outlaw auras in the first 40 s of the crowd: seconds up of 40, reference +24 against our stands' mean."""
from common import *
import sys
def up(ev,a,b):
    on=None;s=0;ev=sorted(ev)
    if ev and ev[0][1]!='on': on=-1e9
    for t,w in ev:
        if w=='on': on=t if on is None else on
        elif on is not None: s+=max(0,min(b,t)-max(a,on)); on=None
    if on is not None: s+=max(0,b-max(a,on))
    return s
spec=sys.argv[1]
r=[x for x in refs() if x['level']==24][0]; p=[q for q,v in r['who'].items() if v==spec][0]
A=C.defaultdict(list)
for t,ty,k,a,src,tgt,_ in r['raw']['auras']:
    if tgt==p and ty=='Buffs': A[a].append((t,'on' if k in('applybuff','refreshbuff','applybuffstack','removebuffstack') else 'off'))
w=crowd(r)[2][0][0]; ref={a:up(e,w,w+40) for a,e in A.items()}
O=C.defaultdict(list); n=0
for s in ours():
    W=crowd(s)[2]
    if not W: continue
    w=W[0][0]; g=[q for q,v in s['who'].items() if v==spec][0]; B=C.defaultdict(list); n+=1
    for t,q,f,x,y,d in s['raw']['rows']:
        if q==g and f=='metrics.aura': B[d['spell']].append((t,'off' if d['what'] in('remove','expire','removed') else 'on'))
    for a,e in B.items(): O[a].append(up(e,w,w+40))
print('stands',n)
for a in sorted(set(ref)|set(O),key=lambda a:-ref.get(a,0)):
    x,y=ref.get(a,0),sum(O[a])/n
    if abs(x-y)>4: print(a,'%.0f %.0f'%(x,y))
