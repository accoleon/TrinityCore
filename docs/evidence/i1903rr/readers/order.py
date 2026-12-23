"""order.py: the order of deaths of the logged fights replayed under each rule against the logged order (share of pairs in the logged order; pairs within 3 s left out)"""
from sim import *
def deaths(al,aT,fT,p,until,eff=.65,dt=.5):
    al=dict(al);t=0;held=None;d={}
    while al and t<min(until,300):
        n=len(al);b=min(n,14);ar=look(aT,b);fo=look(fT,b)
        if n>=3: held=pick(al,held,p)
        elif held not in al: held=min(al)
        for g in list(al):
            e,l,f=al[g]; l-=(ar+fo*(1-eff)/n+(fo*eff if g==held else 0))*dt
            if l<=0: d[g]=t; del al[g]
            else: al[g]=(e,l,f)
        t+=dt
    return d
for k in('26968381','22980036'):
    aT,fT=tab([k]); s=S[k]
    for nm,p in(('now',P0),('hold 1.2',{**P0,'hold':1.2}),('Totemcaller plain',{**P0,'summ':2}),('hold 1.2, Totemcaller plain',{**P0,'summ':2,'hold':1.2}),('health only',dict(P0,summ=0,ends=0,sec=50.,hold=1.05))):
        ok=n=0
        for t,nx,al in starts(k):
            d=deaths(al,aT,fT,p,nx-t); g=[x for x in al if x in d]
            for i in range(len(g)):
                for j in range(i):
                    a,b=s.kill[g[i]],s.kill[g[j]]
                    if abs(a-b)<3 or s.ent[g[i]]==s.ent[g[j]] or d[g[i]]==d[g[j]]: continue
                    n+=1; ok+=(a<b)==(d[g[i]]<d[g[j]])
        print(k,nm,'pairs',n,'in the logged order %.2f'%(ok/n))
