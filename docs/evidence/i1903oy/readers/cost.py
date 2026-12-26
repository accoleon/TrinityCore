# the presses the danger rule adds: a danger that begins with a decided defensive ready, none standing (known: hits within 3 s, the loss of the last 3 s)
# usage: <directory with on.sqlite (run 4) and ov.sqlite (run 2)>
from base import *
from hold import track,A
import statistics as S
for db,M in A.items():
    out=[]
    for grp,sel in(('tanks',lambda s:s in(104,250)),('others',lambda s:s not in(104,250,268))):
        n=0;mins=0;l8=[];own=0
        for m in M:
            if not sel(m['spec']) or not m['H']: continue
            if 'pt' not in m: track(m)
            T=m['T'];H=m['H']; mins+=T[-1]/60; rd={s:0 for s in DEC[m['spec']] if s not in(49028,586)}; cov=-9; own+=sum(s in rd for _,s in m['P'])
            t=0
            while t<T[-1]:
                i=bisect.bisect_left(T,t)
                a=bisect.bisect_left(T,t-3); 
                if a<len(T) and T[a]<t+3 and t>cov:
                    hp=m['ph'][max(0,bisect.bisect_right(m['pt'],t)-1)]; lost=sum(h[4] for h in H[a:i]); f3=sum(h[1] for h in H[i:bisect.bisect_left(T,t+3)]); l=sum(h[1] for h in H[i:bisect.bisect_left(T,t+8)])
                    if (hp<=50 or hp-max(lost,f3)<=35) and max(l,lost*8/3)>=25:
                        r=[s for s in rd if rd[s]<=t]
                        if r: s=r[0]; rd[s]=t+DEC[m['spec']][s]; cov=t+7; n+=1; l8.append(l)
                t+=.5
        out.append(f'{grp}: {n} danger presses, {n/mins:.2f} a minute (own presses in the wave {own/mins:.2f}), 8 s loss {S.median(l8):.0f}, nothing under {sum(x<=0 for x in l8)/len(l8):.0%}')
    print(db,' | '.join(out))
