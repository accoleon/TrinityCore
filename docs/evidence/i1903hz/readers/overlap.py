"""Leftover `overlap` rows while the Avatar of Determination fights the party: the next pull's distance, the damage dealers' distances to the tank."""
from common import *
import math
n=k=0
for P in parties():
    tags=[]; 
    for r in P.ev("feature='damage' and type in('done','white') and json_extract(payload,'$.target')='Avatar of Determination'"):
        t=r[0]
        if tags and t-tags[-1][1]<8000: tags[-1][1]=t
        else: tags.append([t,t])
    tank=[g for g,m in P.names.items() if m.startswith('Viad')][0]
    for r in P.ev("feature='pull' and type='leftover' and json_extract(payload,'$.result')='overlap'"):
        d=r[5]; n+=1
        w=[a for a,b in tags if a-1500<=r[0]<=b]
        if not w: continue
        pos={}
        for g in P.names:
            q=P.c.execute("select x,y from event where run_id=? and guid=? and t<=? and x is not null order by t desc limit 1",(P.run,g,r[0])).fetchone()
            if q: pos[g]=q
        ds=sorted(round(math.dist(pos[g],pos[tank])) for g in pos if g!=tank and not P.names[g].startswith('Kuko'))
        bar=d['beside_yd']>28 and sum(x<=15 for x in ds)<2; k+=bar
        print(P.set,P.suf,'%d s'%((r[0]-P.o)/1000),'route pull',d.get('route_pull'),'%.0f yd'%d['beside_yd'],'after the tag %.1f s'%((r[0]-w[0])/1000),'dealers',ds,'refused now' if bar else '')
print('overlaps',n,'the rule refuses',k)
