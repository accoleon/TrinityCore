from h import *
from collections import defaultdict
import statistics as st
rows=defaultdict(lambda: defaultdict(list)); keys=defaultdict(int)
ch=defaultdict(list)
for i in sorted(K):
    for p, in c.execute("select payload from event_row where instance_id=? and feature='pull' and type='capacity'",(i,)):
        d=json.loads(p); keys[d.get('result')]+=1
        for a,b in (('inflow','proj_inflow'),('tank_lost','tank_proj_raw'),('tank_dps','row_dps'),('tank_dps','row_tank')):
            if d.get(a) and d.get(b): rows[K[i][1]][d['result']+' '+a+'/'+b].append(d[a]/d[b])
        if 'proj_death_chance' in d and 'deaths' in d: ch[K[i][1]].append((d['proj_death_chance'],d['deaths'],d.get('tank_min',d.get('tank_min_pct'))))
print(dict(keys))
for r in rows:
    for k,v in rows[r].items(): print(r,k,'n',len(v),'median ours/projected',round(st.median(v),2),'quartiles',[round(x,2) for x in st.quantiles(v,n=4)] if len(v)>3 else '')
for r,v in ch.items(): print(r,'gathers',len(v),'expected',round(sum(x[0] for x in v),1),'with a death',sum(x[1]>0 for x in v))
x=[json.loads(p) for p, in c.execute("select payload from event_row where feature='pull' and type='capacity' and payload like '%tank_proj_raw%' limit 1")]
print(x)
