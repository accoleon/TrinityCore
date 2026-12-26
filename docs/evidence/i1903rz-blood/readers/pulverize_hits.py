"""Pulverize 1240280 on members who are not the tank and the seconds healer and ranged members were held in Glacial Tombs (ticks of 1241464, one each 2 s), a key, to Sentinel of Winter's pull. pulverize_hits.py DB..."""
import sys,collections as C;from sides import *
for d in sys.argv[1:]:
    for lv in (20,21):
        n=0;P=C.Counter();H=C.Counter();A=0;K=C.Counter();D=0
        for S in keys(d,'blood'):
            if S['level']!=lv: continue
            n+=1
            for x in S['taken']:
                if S['pull'] and x[0]>S['pull']: continue
                r=S['members'][x[1]][2]
                if r=='dps': r='ranged' if str(S['members'][x[1]][1])=='262' else 'melee'
                if x[4]==1240280: P[r]+=1;A+=(x[5]+x[6])/1e6*(r!='tank');K[r]+=x[10]
                if x[4]==1241464: H[r]+=2
        if n: print(d,f'+{lv}','keys',n,'Pulverize hits a key',{r:round(v/n,2) for r,v in P.items()},'M off the tank a key %.2f'%(A/n),'killed',dict(K),'| seconds held a key',{r:round(v/n) for r,v in H.items()})
