# Pulverize casts and hits: every member in the circle at the cast's start, whether it was hit, entombed (Glacial Tomb tick at/after -2.2 s), left and came back, or never left
from common import *
import math
tot=collections.Counter(); lifes=[]
for P in parties():
    hz=P.ev("feature='avoid' and type='hazard' and json_extract(payload,'$.spell_id')=1240280 and json_extract(payload,'$.what')='ground'")
    casts=[]
    for h in hz:
        if not casts or h[0]-casts[-1][0]>9000: casts.append((h[0],h[5]['hazard_x'],h[5]['hazard_y']))
    tk=P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell') in(1240280,1241464)")
    for t0,cx,cy in casts:
        members={h[1] for h in hz if t0<=h[0]<t0+4000}
        tot['casts']+=1
        hit={r[1]:r for r in tk if r[5]['spell']==1240280 and t0+3000<r[0]<t0+5500}
        for g in members|set(hit):
            tomb=[r[0]-t0 for r in tk if r[1]==g and r[5]['spell']==1241464 and t0-4000<r[0]<t0+4200]
            pos=[(r[0]-t0,math.dist((r[2],r[3]),(cx,cy))) for r in P.ev(f"guid={g} and x is not null",t0,t0+4000)]
            far=max([d for _,d in pos] or [0])
            k='hit' if g in hit else 'out'
            c='entombed to %d s'%(max(tomb)//1000) if tomb and max(tomb)>=1800 else ('left and came back' if far>13.5 else 'never left')
            tot[k,c]+=1
            if k=='hit': print(P.suf,round((t0-P.o)/1000),P.names[g][:4],c,'far %.1f'%far,'last %.1f'%(pos[-1][1] if pos else -1),'tomb ticks',[round(x/1000,1) for x in tomb],'| moves',[(round(a/1000,1),round(b)) for a,b in pos[::max(1,len(pos)//9)]])
for k,v in tot.items(): print(k,v)
