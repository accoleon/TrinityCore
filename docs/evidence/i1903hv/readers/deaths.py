# first two deaths of the first pull: damage taken in the 8 s before; and what each Bonespike Slam hit
from common import *
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    T,E=H[0][1],H[0][2] or P['end']
    ev=[(t-T,g,k,J(p)) for t,g,k,p,x,y in P['ev'] if T<=t<=E+1]
    dead=[(t,g) for t,g,k,d in ev if k=='death.died'][:2]
    print('==',P['s'],H[0][3],round(E-T))
    for t0,g0 in dead:
        s=C.Counter()
        for t,g,k,d in ev:
            if k=='damage.taken' and g==g0 and t0-8<=t<=t0+.2: s[(d.get('spell_name') or d.get('spell') or 'melee')]+=d['damage']
        print('  ',round(t0),P['M'][g0],{str(a):f"{b/1000:.0f}k" for a,b in s.most_common(5)})
    slam=C.defaultdict(list)
    for t,g,k,d in ev:
        if k=='damage.taken' and d.get('spell') in(1235129,1235405,1235130): slam[round(t/5)*5].append(P['M'][g])
    print('   slam hits',{a:sorted(set(b)) for a,b in slam.items()})
