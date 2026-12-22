# at each +24 pull of The Hoardmonger: own defensives and damage cooldowns with nominal recovery left, members alive, battle resurrection charges
from common import *
DEF={'Brew':(115203,122278,132578,322507,115399,1241059),'Resto':(108271,79206,198103),'Feral':(22812,61336,22842),'Arms':(118038,23920,190456),'Outlaw':(5277,31224,185311)}
DMG={'Brew':(132578,322109),'Feral':(102543,1261867),'Arms':(107574,446035),'Outlaw':(13750,51690,381989,1277933)}
RAID=(108280,98008,97462)
for P in parties():
    if P['lv']!=24: continue
    ev=[(t,g,k,J(p)) for t,g,k,p,x,y in P['ev']]; prev=None
    for i,e in enumerate([e for e in P['enc'] if 'Hoard' in e[0]]):
        T=e[1]; last={}
        for t,g,k,d in ev:
            if t<T-.5 and k=='cooldown.cast': last[(P['M'][g],d['spell'])]=t+d['cooldown_ms']/1000-T
            if t<T-.5 and k=='rotation.cast_unverified' and d['spell']==98008: last[('Resto',98008)]=t+180-T
        rest=lambda S: {f"{m[:3]}{s}":round(r) for (m,s),r in last.items() if r>0 and s in S.get(m,())}
        raid={s:round(r) for (m,s),r in last.items() if s in RAID and r>0}
        alive={g:True for g in P['M']}
        for t,g,k,d in ev:
            if t<T: 
                if k=='death.died': alive[g]=False
                if k in('death.revived',): alive[g]=True
        call=[d.get('charges') for t,g,k,d in ev if k=='recovery.call' and t<T][-1:]
        early=sum(1 for t,g,k,d in ev if k=='death.died' and T<=t<T+205)
        dmg=rest(DMG); print(P['s'],ARM[P['s']][4:],i+1,e[3],'| wipe to pull',round(T-prev) if prev else '-','| alive',sum(alive.values()),'| raid cooldowns recovering',raid,'| own defensives',rest(DEF),'| damage',len(dmg),'of 10, sum',sum(dmg.values()),'| battle res charges last read',call,'| deaths before 205 s',early)
        prev=e[2]
