"""Party run 1 of i1903ea: spirits lost to hits on the caster during the vessel's 2 s channel (each direct hit takes 0.5 s of it, two at most count).
By the core's rule before the fix every direct hit counts; after it only a melee swing."""
from a5 import *
for lab,P in (('ours +24',P24),('ours +20',P20)):
    U=0; lost=collections.Counter(); hit=0
    for n in P:
        r=ours(n); ev=r.d['ev']
        for e in ev:
            if e[2]=='trinket/used' and e[5]['spell']==1291894 and e[5]['result']==0:
                U+=1; H=[(x[0]-e[0],x[5]) for x in ev if x[2]=='damage/taken' and x[1]==e[1] and e[0]<=x[0]<e[0]+2 and x[5]['kind']!='periodic' and x[5]['health_removed']]
                hit+=bool(H)
                for rule in ('before','after'):
                    end=2.0; k=0
                    for t,d in H:
                        if (rule=='before' or d['kind']=='melee') and t<end and k<2: end-=.5; k+=1
                    lost[rule]+=5-sum(o<=max(end,0)+1e-6 for o in (0,.5,1,1.5,2))
    print(lab,'uses',U,'spirits',U*5,'| uses with a direct hit on the caster',hit,'| spirits lost before the fix',lost['before'],f"({lost['before']/U/5:.0%})",'after',lost['after'],f"({lost['after']/U/5:.0%})")
