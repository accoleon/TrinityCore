"""wipes.py: run 11's pulls after a wipe against first pulls: health, mana, buffs, cooldowns and Bloodlust at the pull; members out of the healer's 40 yd"""
from lib import *
import math,statistics as st
prev={}
for db in('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        s=db[:3]+' '+next(iter(nm.values()))[0][-2:]; K=[g for g,x in nm.items() if x[0].startswith('Kuko')][0]
        q=','.join(map(str,nm)); L=[]
        mana=[d['power_before'] for t,g,ty,d in ev(c,R,nm,a-4000,a+15000,"feature='rotation' and type='cast_verified'") if g==K and d.get('power_before',0)>1000][:1]
        lust=any(d.get('spell') in(2825,32182) for t,g,ty,d in ev(c,R,nm,a-3000,a+20000,"feature in('rotation','cooldown')"))
        pots=[nm[g][0][:4] for t,g,ty,d in ev(c,R,nm,a-1500,a+3000,"feature='consumable' and type='used'")]
        cd={}
        for t,g,ty,d in ev(c,R,nm,a-180000,a,"feature='rotation' and type in('cast_verified','cast_unverified') or feature='cooldown' and type='cast'"):
            for sp,n,r in((108280,'HTT',120),(98008,'SLT',180),(97462,'Rally',180),(108271,'Astral',120),(61336,'SI',180),(118038,'DbtS',120)):
                if d.get('spell')==sp and (t-a)/1000+r>0: cd[n]=round((t-a)/1000+r)
        dead=[t for t,g,ty,d in ev(c,R,nm,a,b,"feature='damage' and type='taken'") if d.get('killed')]; fd=min(dead,default=b)
        P={g:[(t,x,y) for t,x,y in c.execute("select t,x,y from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and x is not null order by t",(R,g,a,fd))] for g in nm}
        far=n=0
        for sec in range(0,int((fd-a)/1000),2):
            t=a+sec*1000; at={}
            for g,v in P.items():
                w=[p for p in v if abs(p[0]-t)<1500]
                if w: at[g]=min(w,key=lambda p:abs(p[0]-t))
            if K in at:
                for g in at:
                    if g!=K: n+=1; far+=math.dist(at[g][1:],at[K][1:])>40
        after=prev.get(s); prev[s]=res
        print(s,res,f'{(b-a)/1000:.0f}s','pull after a '+after if after else 'first pull','| healer mana k',mana and round(mana[0]/1e3),'| Bloodlust',lust,'| potions',len(pots),'| still recovering (s left)',cd,f'| out of 40 yd {far} of {n}')
