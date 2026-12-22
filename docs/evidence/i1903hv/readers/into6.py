# the members going into bellow 6 of the first pull: health before its first hit, own defensives in the 6 s before, Toxic Spores and Bonespiked damage in the 8 s before and after, mana, dead
from common import *
from state_own import OWN
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    n,T,E,res,i=H[0]; ev=[(t-T,g,k,J(p)) for t,g,k,p,x,y in P['ev'] if T<=t<=E+1]
    b=[]
    for t,g,k,d in ev:
        if k=='damage.taken' and d.get('spell') in(1235125,1234681) and d['kind']=='spell' and (not b or t-b[-1]>15): b.append(t)
    x=[z for z in b if 200<=z<=222]
    if not x: print(P['s'],ARM[P['s']][4:],res,'no bellow 6'); continue
    x=x[0]; hp={}; sp=C.Counter(); bel=C.Counter()
    for t,g,k,d in ev:
        if k=='damage.taken':
            if t<x-.05 and x-12<t: hp[P['M'][g]]=round(100*(d['hp'])/d['max_hp'])
            if x-8<=t<=x+8 and d['spell'] in(1234846,1235405): sp[P['M'][g]]+=d['damage']
            if x-.1<=t<=x+9 and d['spell'] in(1235125,1234681): bel[P['M'][g]]+=d['damage']
    own=[P['M'][g][:3] for t,g,k,d in ev if k=='cooldown.cast' and d['spell'] in OWN and x-6<=t<=x+1]
    al=[P['M'][g] for t,g,k,d in ev if k=='death.died' and t<x-1]
    dead=[P['M'][g][:3] for t,g,k,d in ev if k=='death.died' and x-1<=t<=x+9]
    print(P['s'],ARM[P['s']][4:],res,'at',round(x),'| health last read',hp,'| own defensives',own,'| spores and spikes k',{m[:3]:round(v/1000) for m,v in sp.items()},'| bellow k',{m[:3]:round(v/1000) for m,v in bel.items()},'| dead before',al,'| dead',dead)
