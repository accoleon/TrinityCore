"""Every raid haste cast of our parties: second from key start, the stand it fell in, creatures struck in the next 10 s, potions and
cooldowns within 10 s, the end of the exhaustion, and every later fight of 4+ creatures or 25 s that started with it ready and got none."""
from replay import *
for d in('df','dg'):
    for k,o in build(d).items():
        if not o['dmg']: continue
        rec=PartyRec(o); act=sorted(x[0] for x in o['lust'] if not x[1].get('what')); fs=rec.fights(); out=[]
        for t in act:
            f=next((f for f in fs if f[0]-3<=t<=f[1]+3),None)
            pots=sum(abs(p[0]-t)<=10 for p in o['pots']); cds=sum(abs(c[0]-t)<=10 for c in o['cds'])
            out.append(f"{t:.0f}s (+{t-f[0] if f else -1:.0f}s in fight, {len(rec.struck(t,t+10))} creatures, {rec.dealt(t,t+40)/1e6:.0f}M in 40 s, potions {pots}, cooldowns {cds}, blocked to {t+600:.0f}s)")
        miss=[]
        for a,b in fs:
            n=len(rec.struck(a,b))
            if any(t<=a<t+600 for t in act) or any(a-3<=t<=b+3 for t in act): continue
            if n>=4 or b-a>=25: miss.append(f"{a}-{b}s/{n}")
        print(f"i1903{d} run {k[0]} {o['members'][0][-2:]}: cast "+'; '.join(out)+' | ready and unused: '+(', '.join(miss) or 'none')+' | potions at '+','.join(f"{p[0]:.0f}" for p in sorted(o['pots'])))
