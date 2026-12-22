"""deaths.py: every death of the fifteen +24 pulls: the hits of its last 6 s, the own defensive standing, whether its potion was spent, how many were already dead"""
from lib import *
NM={1234846:'Toxic Spores',1234734:'Supplies throw',1235125:'Hearty Bellow',1234681:'Ravenous Bellow',1245593:'Putrid Burst',1235129:'slam',1235405:'slam bleed',0:'melee'}
DF={22812:'Barkskin',61336:'Survival Instincts',5487:'Bear Form',108271:'Astral Shift',118038:'Die by the Sword',386208:'Defensive Stance',1966:'Feint',31224:'Cloak'}
G=collections.Counter()
for db in('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        T=[(t,g,d) for t,g,ty,d in ev(c,R,nm,a,b+500,"feature='damage' and type='taken'")]; dd=[(t,g,d) for t,g,d in T if d.get('killed')]
        au=[(t,g,d) for t,g,ty,d in ev(c,R,nm,a-15000,b,"feature='metrics' and type='aura'") if d['spell'] in DF]
        pot={g:t for t,g,ty,d in ev(c,R,nm,a+2000,b,"feature='consumable' and type='used'") if d.get('item')==271884}
        for n,(t,g,d) in enumerate(dd):
            w=[(u,e) for u,h,e in T if h==g and t-6000<=u<=t]; up=set()
            for u,h,e in au:
                if h==g and u<=t: (up.add if e['what']=='apply' else up.discard)(DF[e['spell']])
            heal=[nm[h][0][:4] for u,h,e in dd[:n]]
            hd='healer dead' if 'Kuko' in heal else 'first death' if not n else f'after {n}'
            G[('kill' if res=='kill' else 'wipe',hd if hd!='after %d'%n else 'healer alive',NM.get(d['spell'],d['spell']))]+=1
            print(db[:3],nm[g][0][-2:],res,f'{(t-a)/1000:5.1f} s',nm[g][0][:4],hd,'|',' '.join(f"{(u-t)/1000:+.1f} {NM.get(e['spell'],e['spell'])} {100*e['health_removed']/e['max_hp']:.0f}%" for u,e in w if e['health_removed']>.03*e['max_hp'])[-330:],'| own',sorted(up) or 'none','| potion','used' if g in pot and pot[g]<t else 'unused')
for k,v in sorted(G.items(),key=lambda x:-x[1]): print(v,*k)
