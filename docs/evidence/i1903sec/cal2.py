from h import *
from collections import defaultdict
R=defaultdict(list); O=defaultdict(list); why=defaultdict(int)
for i in sorted(K):
    last=None; ov=None
    for t,ty,p in c.execute("select t,type,payload from event_row where instance_id=? and feature='pull' and type in('capacity','leftover') order by t",(i,)):
        d=json.loads(p); r=d.get('result')
        if ty=='capacity' and r=='decide': last=d.get('proj_death_chance')
        if ty=='capacity' and r=='outcome' and last is not None:
            R[K[i][1]].append((last,d.get('outcome'))); last=None
c2=[json.loads(p) for p, in c.execute("select payload from event_row where feature='pull' and type='capacity' and payload like '%\"outcome\"%' limit 1")]
print(sorted(c2[0]) if c2 else '')
for r,v in sorted(R.items()): print(r,'gathers',len(v),'expected',round(sum(a for a,_ in v if a and a>=0),1),'outcomes',dict(__import__('collections').Counter(b for _,b in v)))
