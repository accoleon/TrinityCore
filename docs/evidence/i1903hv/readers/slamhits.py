# damage events of the first Bonespike Slam in the first pull: 90 to 112 s, per spell (bellow left out)
from common import *
import re
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    T=H[0][1]; print('==',P['s'])
    for t,g,k,p,x,y in P['ev']:
        r=t-T
        if 95<=r<=112 and k=='damage.taken':
            d=J(p)
            if d['kind']!='melee' and d.get('source_entry')==241812 and d['spell'] not in(1235125,1234681,1234846) or d.get('spell') in(1235129,1235405,1235130): print(f"  {r:6.1f} {P['M'][g]} {d['spell']} {d['kind']} original {d['original']/1000:.0f}k taken {d['damage']/1000:.0f}k absorbed {d.get('absorbed',0)/1000:.0f}k")
