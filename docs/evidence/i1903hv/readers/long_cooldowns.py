# long damage cooldowns used in the 150 s before the first pull and in its first 40 s
from common import *
DMG={'Brew':(132578,322109),'Feral':(102543,1261867),'Arms':(107574,446035),'Outlaw':(13750,51690,381989,1277933)}
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    T=H[0][1]; u=[t-T for t,g,k,p,x,y in P['ev'] if k=='cooldown.cast' and J(p)['spell'] in DMG.get(P['M'][g],())]
    print(P['s'],ARM[P['s']][4:],H[0][3],'before',sum(-150<=t<=0 for t in u),'first 40 s',sum(-1<=t<=40 for t in u))
