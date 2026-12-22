"""rally.py: Rallying Cry in the first gather: for each second with two members at 70 % or less (the row's health condition) what else stood: loss landed (i1903hs), an effect under 10 s, somebody's projection (party incoming)"""
from lib import *
exec(open('gate.py').read().split('def scan')[0].split('"""',2)[2])
for r in('r4','r5'):
    n=0
    for k in store:
        if k[0]!=r:continue
        M,loss,hp,press,inc,dead,lv,reas=store[k]
        end=100;s2=eff=land=0;free=[]
        rc=[a for a,_,q,_,_ in press if q==97462 and a<=end]
        for i in range(0,2*end):
            u=i/2
            if rc and u>rc[0]:break
            st_=[]
            for g in M:
                h=[v for t,z,v in hp if z==g and u-8<t<=u]
                st_.append(h[-1] if h else 100)
            if sum(x<=70 for x in st_)<2:continue
            s2+=.5;l,low,dy,ic=at(store,k,u)
            o=max([a for a,g,q,_,_ in press if a<u] or [-99])
            if u-o<10:eff+=.5
            elif not(low<=40 or(l>=150 and low<=80)):land+=.5
            else:free.append((u,round(l),round(low),round(ic)))
        print(r,k[1],'+%d'%lv,'pressed',[round(a) for a in rc],'| two at 70: %.1f s, effect running %.1f, not landed %.1f, row own projection or order only %.1f'%(s2,eff,land,len(free)/2),free[:4])
