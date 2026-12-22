# the healer at every bellow it meets without Astral Shift: hit, ticks, healing on it per 2 s, its casts from -8 to +10 s
from lib import *
N={1064:'CH',77472:'HW',61295:'RT',5394:'HST',1267068:'SST',444995:'Surg',73685:'UL',108280:'HTT',98008:'SLT',378081:'NS',108271:'Astral',79206:'SG',51505:'LvB',470411:'FS',188196:'LB',383013:'PCT',77130:'Pur',33697:'BF',108287:'TP',2825:'BL',58875:'SW',192077:'WR'}
for db in ('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        s=next(iter(nm.values()))[0][-2:]; K=[g for g,n in nm.items() if n[0].startswith('Kuko')][0]; kn=nm[K][0]
        T=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b+500,"feature='damage' and type='taken'") if g==K]
        H=[(t,g,d) for t,g,ty,d in ev(c,R,nm,a,b+500,"feature='heal' and type='done'") if d['target']==kn]
        C=[(t,d['spell']) for t,g,ty,d in ev(c,R,nm,a,b+500,"feature='rotation' and type in('cast_verified','cast_unverified')") if g==K]
        for t,d in T:
            if d['spell'] not in(1235125,) or d['kind']!='spell': continue
            tk=[(u,x) for u,x in T if t<u<=t+10500]
            low=min([x['hp'] for u,x in tk]+[d['hp']])/d['max_hp']
            hh=[sum(x['effective'] for u,g,x in H if t+2000*k<=u<t+2000*k+2000)/d['max_hp']*100 for k in range(5)]
            oth=sum(x['health_removed'] for u,x in tk if x['spell']!=1235125)/d['max_hp']*100
            cs=[f"{N.get(x,x)}@{(u-t)/1000:.1f}" for u,x in C if t-6000<=u<=t+8000]
            print(f"{db[:3]} {s} {res} {(t-a)/1000:5.1f} max {d['max_hp']/1e3:.0f} hit {100*d['health_removed']/d['max_hp']:.0f}% hp after {100*d['hp']/d['max_hp']:.0f} low {100*low:.0f}% bleed {sum(x['health_removed'] for u,x in tk if x['spell']==1235125)/d['max_hp']*100:.0f}% other {oth:.0f}% healed/2s {' '.join('%.0f'%x for x in hh)} | {' '.join(cs)}")
