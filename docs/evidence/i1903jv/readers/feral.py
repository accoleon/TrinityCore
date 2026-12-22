# the Feral at each volley and bellow: health before, throws taken, lowest, what stood on it
from lib import *
A={22812:'Bark',61336:'SI',5487:'Bear',22842:'FR',98008:'SLT',97463:'Rally'}
tot=collections.defaultdict(list)
for db in('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        T0=[g for g,x in nm.items() if x[0].startswith('Tufl')][0]
        T=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='damage' and type='taken'") if g==T0]
        au=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='metrics' and type='aura'") if g==T0 and d['spell'] in A]
        dead=min([t for t,d in T if d.get('killed')],default=1e18)
        for v in range(6):
            t0=a+30300+40100*v
            if t0>min(b,dead): break
            w=[(t,d) for t,d in T if t0<=t<=t0+8000]
            if not w: continue
            th=[d for t,d in w if d['spell']==1234734]
            low=min(100*d['hp']/d['max_hp'] for t,d in w); st0=[100*(d['hp']+d['health_removed'])/d['max_hp'] for t,d in w][:1][0]
            up={A[d['spell']] for t,d in au if d['what']=='apply' and t0-9000<=t<=t0+7000}
            tot[v+1].append((round(st0),len(th),round(low),'+'.join(sorted(up)) or '-','DEAD' if dead<=t0+9000 else ''))
for v in tot: print('volley',v,sorted(tot[v],key=lambda x:x[2]))
