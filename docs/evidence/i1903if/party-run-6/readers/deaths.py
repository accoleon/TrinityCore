"""deaths.py DB RUN: the first death of each wipe cycle (since the start or the last recovery.resume/wipe): who, second, what it fought, the hits of the last 6 s."""
from common import *
for P in parties():
    armed=True; print(f"== {P['s']} {ARM[P['s']]}")
    for i,(t,g,k,p,x,y) in enumerate(P['ev']):
        if k=='recovery.resume': armed=True
        if k=='death.died' and armed:
            armed=False; d=J(p); hits=C.Counter(); n=C.Counter(); fought=C.Counter(); mx=d.get('bot_max_hp') or 1
            for tt,gg,kk,pp,_,_ in P['ev']:
                if t-12<=tt<=t+.05 and kk=='damage.taken':
                    e=J(pp); 
                    if e.get('source_entry'): fought[e['source']]+=0; fought[e['source']]=fought[e['source']]
                    if gg==g and tt>=t-6: hits[(e['source'],e['spell'])]+=e.get('health_removed',e.get('damage',0)); n[(e['source'],e['spell'])]+=1
                    fought.setdefault(e['source'],0); fought[e['source']]+=1
            print(f"  {t:.0f} {P['M'][g]} < {d.get('killer_name')} | fought {', '.join(k for k,v in fought.most_common(4))} | 6 s: "+", ".join(f"{s} {'melee' if sp==0 else sp} {100*v/mx:.0f}% x{n[(s,sp)]}" for (s,sp),v in hits.most_common(4)))
