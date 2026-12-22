# where Rallying Cry's cast came from, and the raid cooldown plan, in the +24 first pulls
from common import *
for P in parties():
    if P['lv']!=24: continue
    e=[e for e in P['enc'] if 'Hoard' in e[0]][0]; T,E=e[1],e[2]
    print('==',P['s'],e[3],round(E-T))
    last=None
    for t,g,k,p,x,y in P['ev']:
        if not T-1<=t<=E: continue
        d=J(p)
        if k in('rotation.defensive_order','cooldown.cast','timeline.group_cooldown') and d.get('spell')==97462:
            print(f"   {t-T:6.1f} {k} {p[:230]}")
        if k=='controller.order' and d.get('spell')==97462 and d.get('state') in('issued','fired','cancelled','missed'):
            print(f"   {t-T:6.1f} order {d['kind']} {d['state']} {d.get('reason')} {({z:d[z] for z in d if z in('driver','due_in_ms','eta_ms','window','why','what')})}")
        if k=='controller.cooldown_plan' and d.get('spell') in (97462,):
            print(f"   {t-T:6.1f} plan {d['what']} {d['status']} {d['reason']} driver {d['driver']} eta {d['eta_ms']/1000:.0f} -> bellow at {t-T+d['eta_ms']/1000:.0f} weight {d['weight']/1e6:.1f}")
