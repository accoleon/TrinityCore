# Where members go for shelter during route pulls 19-21, and the creatures that begin a fight within 25 yd of a member in the 12 s after its shelter order: outside the route or a later route pull
from common import *
import math
tot=collections.Counter(); n=collections.Counter()
for P in parties():
    tg=P.ev("feature='shelter' and type='target' and json_extract(payload,'$.result')='picked'")
    n.update((P.set,t[5]['index']) for t in tg)
    eng=P.ev("feature='pull' and type='engaged'")
    seen=set()
    for t,g,x,y,ty,p in eng:
        r=route.get(p['spawn_id'],0)
        if p['in_pack']: continue
        near=[(q[0],q[1],q[5]['index'],q[5]['via']) for q in tg if 0<=t-q[0]<=16000 and math.dist((q[5]['spot_x'],q[5]['spot_y']),(p['x'],p['y']))<25]
        if not near: continue
        k=(P.set,P.suf,t//5000)
        if k in seen: continue
        seen.add(k); print(P.set,P.suf,f"{(t-P.o)/1000:.0f}",p['name'],p['spawn_id'],'route',r,'victim',p['victim'][:4],'shelter',near[-1][2],near[-1][3],P.names[near[-1][1]][:4]); tot[(P.set,p['name'],r,near[-1][2])]+=1
print(tot); print(n)
