# the healer from 4 s before to 5 s after bellows 3 and 6
from lib import *
NM={1064:'CH',8004:'HW',77472:'HWh',61295:'RT',114942:'HTT',73921:'Rain',52042:'HST',1267745:'SST',31616:'NatGuard',1295247:'POTION',379:'ES',382024:'EL',1263002:'rune',382311:'AA',462425:'SurgRT',1268684:'SSTb',1234846:'SPORES',1234734:'THROW',1235125:'BELLOW',1234681:'BELLOW',1235129:'slam'}
import sys
want=sys.argv[1:]
for db in('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        s=db[:3]+next(iter(nm.values()))[0][-2:]+res[:1]; K=[g for g,n in nm.items() if n[0].startswith('Kuko')][0]
        T=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='damage' and type='taken'") if g==K]; H=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='heal' and type='done'") if d['target']==nm[K][0]]
        pot=[(nm[g][0][:4],round((t-a)/1000,1),d.get('item') or d.get('spell')) for t,g,ty,d in ev(c,R,nm,a,b,"feature='consumable' and type='used'")]
        pt=[round((t-a)/1000,1) for t,d in H if d['spell']==1295247]; ng=[round((t-a)/1000,1) for t,d in H if d['spell']==31616]
        print(s,'potion heal at',pt,'Nature Guardian',ng,'| used',[x for x in pot if x[1]>0])
        hits=[]
        for t,d in T:
            if d['spell'] in(1234681,1235125) and (not hits or t-hits[-1]>15000): hits.append(t)
        for k in(3,6):
            if s not in want or len(hits)<k: continue
            h=hits[k-1]; L=[]
            for t,d in T:
                if h-4000<=t<=h+5000: L.append((t,f"-{NM.get(d['spell'],d['spell'])} {d['health_removed']//1000} (abs {d.get('absorbed',0)//1000}) ->{round(100*d['hp']/d['max_hp'])}%/{d['max_hp']//1000}"))
            for t,d in H:
                if h-4000<=t<=h+5000 and d['effective']>15000: L.append((t,f"+{NM.get(d['spell'],d['spell'])} {d['effective']//1000}"))
            print('  bellow',k,' ; '.join(f"{(t-h)/1000:+.1f} {x}" for t,x in sorted(L,key=lambda q:q[0])))
