# per wave: target orders on totems, distance, strikes, for each member
from q import *
import collections
tot={u:v for u,v in units.items() if v[0]==272074}
low={v[2]:u for u,v in tot.items()}
k=sys.argv[1]; a,b=float(sys.argv[2]),float(sys.argv[3])
i,t0=K[k]; ms=members(i,t0); q=','.join(map(str,ms))
for t,g,p in c.execute("select t,guid,payload from event_row where instance_id=? and type='order' and t between ? and ? and payload like '%272074%' order by t",(i,t0+a*1000,t0+b*1000)):
    d=json.loads(p)
    if d.get('state') in('issued','accepted','refused','missed','cancelled','fired','landed','replaced','closed') or 1:
        print(f"{(t-t0)/1000:8.2f}",d.get('bot','')[:6],nm(g) if g else '',d.get('kind'),d.get('state'),'#%s'%d.get('target_guid'),d.get('role',''),d.get('why',d.get('reason','')),'yd',d.get('distance',d.get('yd','')),{x:y for x,y in d.items() if x in('walk_yd','held_ms','dealt','walk_ms','close_reason','refusal','rate','left')})
