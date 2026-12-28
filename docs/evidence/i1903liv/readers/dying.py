# in the Hoardmonger fight: spans with two members at 40 % or less (or one at 25 %) losing health to the bleed, and the group cooldowns used within 3 s before / 8 s after
from q import *
import collections
tot=0
for k in sorted(K):
    i,t0=K[k]; ms=members(i,t0); q=','.join(map(str,ms))
    b=[t for t, in c.execute(f"select t from damage_taken where instance_id=? and guid in ({q}) and spell in (1234681,1235125) order by t",(i,))]
    if not b: continue
    hp={}; spans=[]
    for t,g,h,m in c.execute(f"select t,guid,hp,max_hp from member_sample where guid in ({q}) and t between ? and ? order by t",(b[0]-3000,b[-1]+9000)):
        hp[g]=100*h/m if m else 100
        low=[g2 for g2,v in hp.items() if 0<v<=40]; now=[g2 for g2,v in hp.items() if 0<v<=20]
        near=any(0<=t-x<=9000 for x in b)
        if near and (len(low)>=2 or now):
            if not spans or t-spans[-1][1]>6000: spans.append([t,t,len(low),min(hp[x] for x in low+now)])
            spans[-1][1]=t; spans[-1][3]=min(spans[-1][3],min(hp[x] for x in low+now))
    cds=[(t,json.loads(p).get('spell_name')) for t,p in c.execute(f"select t,payload from event_row where guid in ({q}) and type='group_cooldown' and t between ? and ?",(b[0]-9000,b[-1]+9000))]
    print(k,'spans',[(round((a-t0)/1000),round(lo)) for a,_,_,lo in spans],'| cds',[(round((t-t0)/1000),n) for t,n in cds]); tot+=len(spans)
print(tot)
