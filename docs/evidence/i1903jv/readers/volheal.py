# healing by the healer on struck members in the 7 s after a volley's first hit and the 6 s after a bellow, by number; the healer's casts there
from lib import *
import sys,statistics as st
V=collections.defaultdict(list); CC=collections.defaultdict(collections.Counter); NN=collections.Counter(); M=collections.defaultdict(list)
for db in sys.argv[1:] or ('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        K=[g for g,n in nm.items() if n[0].startswith('Kuko')][0]
        T=list(ev(c,R,nm,a,b,"feature='damage' and type='taken'")); fd=min([t for t,g,ty,d in T if d.get('killed')],default=b)
        H=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='heal' and type='done'") if g==K]
        C=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='rotation' and type in('cast_verified','cast_unverified')") if g==K]
        for sps,l,w in(((1234734,),'Sup',7000),((1234681,1235125),'Bel',6000)):
            ts=[]
            for t,g,ty,d in T:
                if d['spell'] in sps and (not ts or t-ts[-1]>15000): ts.append(t)
            for n,t in enumerate(ts,1):
                if t+w>fd: break
                V[l,n].append(sum(d['effective'] for u,d in H if t<=u<=t+w and not d['target'].startswith('Viad'))/1e3)
                m=[d['power_before'] for u,d in C if u<=t and d.get('power_before',0)>1000]; M[l,n].append(m[-1]/1e3 if m else 284)
                NN[l,n]+=1
                for u,d in C:
                    if t-1000<=u<=t+w: CC[l,n][d['spell']]+=1
for k in sorted(V): print(k,NN[k],'mana %.0fk'%st.median(M[k]),'healed k',round(st.median(V[k])),{s:round(v/NN[k],1) for s,v in CC[k].most_common(8)})
