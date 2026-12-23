# each escort/guard spell away: what the caster did, its distance, and what was lost
from plib import *
R=C.defaultdict(list)
for k,X in D['ours'].items():
    P=PR[k[1]]
    for s in AR:
        m=P['m'][s];op={}
        for t,o in m['o']:
            if o['role'] not in('escort','guard','focus'): continue
            i=o['order_id']
            if o['state'] in('issued','accepted','fired'): op.setdefault(i,(t,o))
            elif i in op:
                a=op.pop(i); R[o['role'],o['target'],s].append((t-a[0])/1000)
for k,v in sorted(R.items(),key=lambda z:-sum(z[1])): print(k,len(v),'%.0f s'%sum(v),'median %.1f'%S.median(v))
