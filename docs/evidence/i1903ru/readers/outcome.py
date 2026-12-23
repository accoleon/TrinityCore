"""The projected draw against the seen one (`capacity` outcome rows), and how many kills have no `kill_from_stand_s`"""
import sqlite3,json,statistics as S
from collections import defaultdict,Counter
c=sqlite3.connect('file:'+__import__('os').environ['EVENTS']+'?mode=ro',uri=True)
A=defaultdict(list); n=Counter()
for (p,) in c.execute("select payload from event where run_id=2 and feature='pull' and type='capacity' and payload like '%\"result\":\"outcome\"%'"):
    d=json.loads(p); n[d['outcome'],d.get('kill_from_stand_s',9)<0 if 'kill_from_stand_s' in d else None, bool(d.get('chain',0)&0x40000000)]+=1
    if d.get('draw_s',-1)>0: A['proj '+('to 13.0' if d['proj_draw_s']<=13.01 else 'over 13')].append((d['draw_s'],d['proj_draw_s']))
print(n)
for k,v in A.items(): print(k,len(v),'seen median %.1f mean %.1f projected %.1f'%(S.median(x[0] for x in v),S.mean(x[0] for x in v),S.mean(x[1] for x in v)))
