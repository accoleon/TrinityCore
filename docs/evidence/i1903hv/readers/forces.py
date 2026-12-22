# forces, offerings and the tank's Stagger at the first hit of the first pull
from common import *
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    T=H[0][1]; f=None; off=C.Counter(); last=None; lastdmg=None
    for t,g,k,p,x,y in P['ev']:
        if t>T: break
        d=J(p)
        if k=='run.keystone_forces': f=(d['forces'],d['forces_need'],round(T-t))
        if 'ffering' in p or 'gate' in k:
            off[k+' '+str(d.get('what') or d.get('state') or d.get('result') or '')]+=1
            if 'have' in d or 'done' in d or 'value' in d: last={z:d[z] for z in('have','need','done','value','count') if z in d}
        if k=='damage.taken' and P['M'][g]=='Brew': lastdmg=(round(T-t,1),d.get('kind'),d.get('stagger') or d.get('staggered'))
    print(P['s'],ARM[P['s']],'forces, need, s before',f,f"{100*f[0]/f[1]:.0f}%" if f else '','| tank last hit before',lastdmg,'| gate rows',dict(off.most_common(6)),last)
