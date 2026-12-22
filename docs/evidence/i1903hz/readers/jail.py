# per party: every wait before a jailer's leg, with the seconds it lasted and what the puller found
from common import *
for P in parties():
    if not P.o: print(P.suf,'no afterboss'); continue
    last=None
    print('==',P.suf,'Sentinel' if P.sp else 'window',round((P.e-P.o)/1000))
    for t,g,x,y,ty,p in P.ev("feature='pull' and type='chain' and json_extract(payload,'$.result') in('jail_wait','jail_go','jail_leave')"):
        print(f"  {(t-P.o)/1000:.1f} ({x:.0f},{y:.0f}) {p['result']} {p['why']} leg {p['leg']} {p['name']} {p['leg_yd']:.0f} yd, fights {p['jailer_fights']}, near {p['near']} close {p['close']} of {p['dealers']}, party {p['party_ms']} held {p['held_ms']} tank {p['tank_hp_pct']:.0f}%")
