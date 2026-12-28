# Astral Shift 108271 against the first Bellow of The Hoardmonger in every key
from q import *
for k in sorted(K):
    i,t0=K[k]; q=','.join(map(str,members(i,t0)))
    b=[t for t, in c.execute(f"select t from damage_taken where instance_id=? and guid in ({q}) and spell in (1234681,1235125) order by t",(i,))]
    if not b: continue
    u=[round((t-t0)/1000,1) for t, in c.execute(f"select t from event_row where guid in ({q}) and type='defensive_order' and json_extract(payload,'$.cast')=108271 and t between ? and ? order by t",(b[0]-12000,b[-1]+4000))]
    print(k,'first bellow',round((b[0]-t0)/1000,1),'astral shift',u)
