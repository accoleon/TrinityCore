"""rank.py: per dealer and part of the run the lost seconds beside the logs', then the causes ranked by seconds above the logs' share times the dealer's damage a second."""
import sys;from cause import *
r,o=pickle.load(open(Path(__file__).parent/'gaps.pkl','rb'))
grp=lambda s:'gathers' if s[:6]=='gather' else 'trash' if s=='trash' else s
def norm(k):
    if 'dungeon' in k or k.startswith('recovery') or 'floor_leave' in k: return 'after a death'
    k=k.replace('UpdateCombatHazardAvoidance ','').replace('chain order','chain'); return k
rows=[];tot=C.Counter()
for sp in ('Arms','Elemental','Outlaw','Feral','Subtlety'):
    for g in ('gathers','trash','The Hoardmonger','Sentinel of Winter','Nalorakk'):
        v=[x for x in o if x['spec']==sp and grp(x['sec'])==g and x['alive']>5]; w=[x for x in r if x['spec']==sp and grp(x['sec'])==g and x['alive']>5 and (g!='gathers' or x['sec']in('gather1','gather2'))]
        if not v or not w: continue
        a=sum(x['alive'] for x in v); b=sum(x['alive'] for x in w); I=sum(q-p for x in v for p,q in x['gaps'])/a; J=sum(q-p for x in w for p,q in x['gaps'])/b; dps=sum(x['dmg'] for x in v)/a/1000
        c=C.Counter()
        for x in v:
            for k,s,_ in causes(x): c[norm(k)]+=s
        print(f"{sp:9s} {g:18s} combat {a:6.0f} casts/min {60*sum(x['n'] for x in v)/a:4.1f} log {60*sum(x['n'] for x in w)/b:4.1f}  idle {100*I:4.1f}% log {100*J:4.1f}%  dps {dps:4.0f}k :: "+'; '.join(f"{k} {100*s/a:.1f}" for k,s in c.most_common(11)))
        ex=max(0,I-J)
        for k,s in c.items(): tot[(g,k)]+=s*dps; tot[('ex',g)]+=0
        tot[('excess',g)]+=ex*a*dps; tot[('all',g)]+=I*a*dps
print()
for k,v in tot.most_common(60): 
    if v: print(f"{v/1000:7.0f}M {k[0]}: {k[1]}")
